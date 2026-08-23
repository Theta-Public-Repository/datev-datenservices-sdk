from __future__ import annotations

from datetime import datetime, timedelta, timezone
from typing import Any
from urllib.parse import urlencode

import httpx

from datev_sdk.catalog import DATEV_SERVICES
from datev_sdk.models import (
    AuthorizeSession,
    ConnectionStatus,
    DatevServiceKey,
    OAuthClientConfig,
    TokenKind,
    TokenRecord,
)
from datev_sdk.oauth.discovery import DiscoveryDocument, load_discovery
from datev_sdk.oauth.pkce import (
    basic_auth_header,
    code_challenge_s256,
    generate_code_verifier,
    generate_nonce,
    generate_state,
)
from datev_sdk.oauth.token_store import TokenStore
from datev_sdk.status import derive_status


def build_scopes(
    service_key: DatevServiceKey,
    token_kind: TokenKind,
    bestand: str | None = None,
) -> list[str]:
    desc = DATEV_SERVICES[service_key]
    scopes = ["openid", "profile", *desc.fach_scopes]
    if token_kind == TokenKind.LONG:
        if not bestand:
            raise ValueError(
                "bestand required for long-lived tokens — obtain it from GET /clients "
                "or your host app settings after the customer is known; it is not a global SDK secret"
            )
        scopes.extend(["offline_access", f"datev:iam:client:{bestand}"])
    # unique preserve order
    seen: set[str] = set()
    out: list[str] = []
    for s in scopes:
        if s not in seen:
            seen.add(s)
            out.append(s)
    return out


class OAuthPkceClient:
    """DATEV Authorization Code + PKCE + revoke + userinfo."""

    def __init__(
        self,
        config: OAuthClientConfig,
        store: TokenStore,
        *,
        http: httpx.AsyncClient | None = None,
    ) -> None:
        self.config = config
        self.store = store
        self._http = http
        self._discovery: DiscoveryDocument | None = None
        self._sessions: dict[str, AuthorizeSession] = {}

    async def _client(self) -> httpx.AsyncClient:
        if self._http:
            return self._http
        return httpx.AsyncClient(timeout=60.0)

    async def discovery(self) -> DiscoveryDocument:
        if self._discovery is None:
            self._discovery = await load_discovery(self.config.environment, client=self._http)
        return self._discovery

    async def start_authorize(
        self,
        service_key: DatevServiceKey,
        *,
        token_kind: TokenKind = TokenKind.SHORT,
        bestand: str | None = None,
    ) -> tuple[str, AuthorizeSession]:
        disc = await self.discovery()
        verifier = generate_code_verifier()
        challenge = code_challenge_s256(verifier)
        state = generate_state()
        nonce = generate_nonce()
        scopes = build_scopes(service_key, token_kind, bestand)
        session = AuthorizeSession(
            service_key=service_key,
            code_verifier=verifier,
            state=state,
            nonce=nonce,
            scopes=scopes,
            token_kind=token_kind,
            bestand=bestand,
        )
        self._sessions[state] = session
        params = {
            "client_id": self.config.client_id,
            "response_type": "code",
            "redirect_uri": self.config.redirect_uri,
            "scope": " ".join(scopes),
            "state": state,
            "nonce": nonce,
            "code_challenge": challenge,
            "code_challenge_method": "S256",
            "enableWindowsSso": "true",
        }
        url = f"{disc.authorization_endpoint}?{urlencode(params)}"
        return url, session

    async def complete_callback(self, code: str, state: str) -> TokenRecord:
        session = self._sessions.pop(state, None)
        if session is None:
            raise ValueError("unknown or expired OAuth state")
        disc = await self.discovery()
        http = await self._client()
        own = self._http is None
        try:
            # Revoke previous RT for this service before storing a new one
            existing = self.store.get(session.service_key)
            if existing and existing.refresh_token:
                try:
                    await self._revoke_raw(http, disc, existing.refresh_token)
                except Exception:
                    pass

            body = {
                "grant_type": "authorization_code",
                "code": code,
                "redirect_uri": self.config.redirect_uri,
                "code_verifier": session.code_verifier,
            }
            headers = {
                "Authorization": basic_auth_header(
                    self.config.client_id, self.config.client_secret
                ),
                "Content-Type": "application/x-www-form-urlencoded",
            }
            resp = await http.post(disc.token_endpoint, data=body, headers=headers)
            data = resp.json() if resp.content else {}
            if resp.status_code >= 400:
                raise RuntimeError(f"token exchange failed: HTTP {resp.status_code} {data}")

            now = datetime.now(timezone.utc)
            at_exp = now + timedelta(seconds=int(data.get("expires_in") or 3600))
            rt_exp = None
            if "refresh_token_expires_in" in data:
                rt_exp = now + timedelta(seconds=int(data["refresh_token_expires_in"]))

            name, email = await self._userinfo(http, disc, data.get("access_token", ""))

            record = TokenRecord(
                service_key=session.service_key,
                environment=self.config.environment,
                token_kind=session.token_kind,
                access_token=data.get("access_token"),
                refresh_token=data.get("refresh_token"),
                access_expires_at=at_exp,
                refresh_expires_at=rt_exp,
                scopes=session.scopes,
                issued_by_name=name,
                issued_by_email=email,
                bestand=session.bestand,
                access_confirmed_at=None,
                status=ConnectionStatus.DISCONNECTED,
            )
            self.store.save(record)
            return record
        finally:
            if own:
                await http.aclose()

    async def confirm_access_rights(
        self,
        service_key: DatevServiceKey,
        client_id: str,
        *,
        clients_base_url: str,
    ) -> TokenRecord:
        """Long-lived: GET clients/{id} must succeed before status=connected."""
        record = self.store.get(service_key)
        if not record or not record.access_token:
            raise ValueError("no token")
        http = await self._client()
        own = self._http is None
        try:
            url = f"{clients_base_url.rstrip('/')}/clients/{client_id}"
            resp = await http.get(
                url,
                headers={
                    "Authorization": f"Bearer {record.access_token}",
                    "X-DATEV-Client-Id": self.config.client_id,
                },
            )
            if resp.status_code >= 400:
                record.status = ConnectionStatus.DISCONNECTED
                record.access_confirmed_at = None
                self.store.save(record)
                raise RuntimeError(f"rights check failed: HTTP {resp.status_code}")
            record.access_confirmed_at = datetime.now(timezone.utc)
            record.bestand = client_id
            record.status = derive_status(
                bool(record.refresh_token),
                record.refresh_expires_at,
                True,
            )
            self.store.save(record)
            return record
        finally:
            if own:
                await http.aclose()

    async def mark_short_connected(self, service_key: DatevServiceKey) -> TokenRecord:
        record = self.store.get(service_key)
        if not record or not record.refresh_token:
            raise ValueError("no token")
        record.access_confirmed_at = datetime.now(timezone.utc)
        record.status = derive_status(True, record.refresh_expires_at, True)
        self.store.save(record)
        return record

    async def refresh(self, service_key: DatevServiceKey) -> TokenRecord:
        record = self.store.get(service_key)
        if not record or not record.refresh_token:
            raise ValueError("no refresh token")
        disc = await self.discovery()
        http = await self._client()
        own = self._http is None
        try:
            body = {
                "grant_type": "refresh_token",
                "refresh_token": record.refresh_token,
            }
            headers = {
                "Authorization": basic_auth_header(
                    self.config.client_id, self.config.client_secret
                ),
                "Content-Type": "application/x-www-form-urlencoded",
            }
            resp = await http.post(disc.token_endpoint, data=body, headers=headers)
            data = resp.json() if resp.content else {}
            if resp.status_code >= 400:
                raise RuntimeError(f"refresh failed: HTTP {resp.status_code} {data}")
            now = datetime.now(timezone.utc)
            record.access_token = data.get("access_token", record.access_token)
            # RT single-use: always take rotated refresh_token when present
            if data.get("refresh_token"):
                record.refresh_token = data["refresh_token"]
            if data.get("expires_in"):
                record.access_expires_at = now + timedelta(seconds=int(data["expires_in"]))
            if data.get("refresh_token_expires_in"):
                record.refresh_expires_at = now + timedelta(
                    seconds=int(data["refresh_token_expires_in"])
                )
            record.status = derive_status(
                bool(record.refresh_token),
                record.refresh_expires_at,
                record.access_confirmed_at is not None,
            )
            self.store.save(record)
            return record
        finally:
            if own:
                await http.aclose()

    async def disconnect(self, service_key: DatevServiceKey) -> dict[str, Any]:
        """
        Revoke at DATEV first. UI success only after 2xx revoke.
        On revoke failure: still delete locally, return error details.
        """
        record = self.store.get(service_key)
        result: dict[str, Any] = {"revoked": False, "deleted": False, "error": None}
        if not record:
            result["deleted"] = True
            return result
        disc = await self.discovery()
        http = await self._client()
        own = self._http is None
        try:
            if record.refresh_token:
                try:
                    await self._revoke_raw(http, disc, record.refresh_token)
                    result["revoked"] = True
                except Exception as exc:
                    result["error"] = str(exc)
            self.store.delete(service_key)
            result["deleted"] = True
            if result["error"] and not result["revoked"]:
                # caller should surface error but local delete happened
                pass
            return result
        finally:
            if own:
                await http.aclose()

    async def _revoke_raw(
        self, http: httpx.AsyncClient, disc: DiscoveryDocument, refresh_token: str
    ) -> None:
        headers = {
            "Authorization": basic_auth_header(self.config.client_id, self.config.client_secret),
            "Content-Type": "application/x-www-form-urlencoded",
        }
        body = {"token": refresh_token, "token_type_hint": "refresh_token"}
        resp = await http.post(disc.revocation_endpoint, data=body, headers=headers)
        if resp.status_code >= 300:
            raise RuntimeError(f"revoke failed: HTTP {resp.status_code}")

    async def _userinfo(
        self, http: httpx.AsyncClient, disc: DiscoveryDocument, access_token: str
    ) -> tuple[str | None, str | None]:
        if not access_token:
            return None, None
        resp = await http.get(
            disc.userinfo_endpoint,
            headers={"Authorization": f"Bearer {access_token}"},
        )
        if resp.status_code >= 400:
            return None, None
        data = resp.json()
        return data.get("name"), data.get("email")
