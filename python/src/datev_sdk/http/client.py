from __future__ import annotations

import logging
from dataclasses import dataclass, field
from datetime import datetime, timezone
from typing import Any, Callable
from zoneinfo import ZoneInfo

import httpx

from datev_sdk.oauth.pkce import redact_headers

BERLIN = ZoneInfo("Europe/Berlin")
logger = logging.getLogger("datev_sdk.http")


@dataclass
class HttpLogEntry:
    timestamp: str
    direction: str  # request | response
    method: str | None = None
    url: str | None = None
    status: int | None = None
    headers: dict[str, str] = field(default_factory=dict)
    body_preview: str | None = None
    transaction_id: str | None = None


HttpLogHook = Callable[[HttpLogEntry], None]


def _ts() -> str:
    return datetime.now(BERLIN).strftime("%H:%M:%S")


class DatevHttpClient:
    """Base HTTP client with redacted tech logging and DATEV headers."""

    def __init__(
        self,
        *,
        oauth_client_id: str,
        access_token: str,
        http: httpx.AsyncClient | None = None,
        log_hook: HttpLogHook | None = None,
    ) -> None:
        self.oauth_client_id = oauth_client_id
        self.access_token = access_token
        self._http = http
        self.log_hook = log_hook

    async def _client(self) -> httpx.AsyncClient:
        return self._http or httpx.AsyncClient(timeout=120.0)

    def _emit(self, entry: HttpLogEntry) -> None:
        if self.log_hook:
            try:
                self.log_hook(entry)
            except Exception:
                logger.exception("http log hook failed")

    async def request(
        self,
        method: str,
        url: str,
        *,
        headers: dict[str, str] | None = None,
        content: bytes | None = None,
        json_body: Any = None,
        params: dict[str, Any] | None = None,
        log_response_body: bool = False,
    ) -> httpx.Response:
        hdrs = {
            "Authorization": f"Bearer {self.access_token}",
            "X-DATEV-Client-Id": self.oauth_client_id,
            **(headers or {}),
        }
        self._emit(
            HttpLogEntry(
                timestamp=_ts(),
                direction="request",
                method=method,
                url=url,
                headers=redact_headers(hdrs),
                body_preview=None if content and len(content) > 2048 else (content.decode("utf-8", "replace") if content else None),
            )
        )
        http = await self._client()
        own = self._http is None
        try:
            resp = await http.request(
                method,
                url,
                headers=hdrs,
                content=content,
                json=json_body,
                params=params,
            )
            rh = {k: v for k, v in resp.headers.items()}
            tx = rh.get("X-Global-Transaction-ID") or rh.get("x-global-transaction-id")
            body_prev = None
            if log_response_body or resp.status_code >= 400:
                text = resp.text
                body_prev = text[:4000] if text else None
            self._emit(
                HttpLogEntry(
                    timestamp=_ts(),
                    direction="response",
                    method=method,
                    url=url,
                    status=resp.status_code,
                    headers=redact_headers(rh),
                    body_preview=body_prev,
                    transaction_id=tx,
                )
            )
            return resp
        finally:
            if own:
                await http.aclose()
