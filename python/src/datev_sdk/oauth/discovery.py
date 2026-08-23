from __future__ import annotations

from dataclasses import dataclass

import httpx

from datev_sdk.catalog import ISSUERS, URL_FALLBACKS
from datev_sdk.models import Environment


@dataclass
class DiscoveryDocument:
    issuer: str
    authorization_endpoint: str
    token_endpoint: str
    revocation_endpoint: str
    userinfo_endpoint: str


async def load_discovery(environment: Environment, *, client: httpx.AsyncClient | None = None) -> DiscoveryDocument:
    issuer = ISSUERS[environment]
    url = f"{issuer}/.well-known/openid-configuration"
    own = client is None
    http = client or httpx.AsyncClient(timeout=30.0)
    try:
        resp = await http.get(url)
        resp.raise_for_status()
        data = resp.json()
        fb = URL_FALLBACKS[environment]
        return DiscoveryDocument(
            issuer=data.get("issuer", issuer),
            authorization_endpoint=data.get("authorization_endpoint", fb["authorization"]),
            token_endpoint=data.get("token_endpoint", fb["token"]),
            revocation_endpoint=data.get("revocation_endpoint", fb["revocation"]),
            userinfo_endpoint=data.get("userinfo_endpoint", fb["userinfo"]),
        )
    except Exception:
        fb = URL_FALLBACKS[environment]
        return DiscoveryDocument(
            issuer=issuer,
            authorization_endpoint=fb["authorization"],
            token_endpoint=fb["token"],
            revocation_endpoint=fb["revocation"],
            userinfo_endpoint=fb["userinfo"],
        )
    finally:
        if own:
            await http.aclose()
