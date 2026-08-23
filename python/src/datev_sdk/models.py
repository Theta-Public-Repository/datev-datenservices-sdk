from __future__ import annotations

from datetime import datetime
from enum import Enum
from typing import Literal

from pydantic import BaseModel, Field


class Environment(str, Enum):
    PRODUCTION = "production"
    SANDBOX = "sandbox"


class TokenKind(str, Enum):
    SHORT = "short"
    LONG = "long"


class ConnectionStatus(str, Enum):
    CONNECTED = "connected"
    EXPIRING = "expiring"
    DISCONNECTED = "disconnected"


DatevServiceKey = Literal[
    "buchungsdatenservice",
    "belegbilderservice",
    "rechnungsdatenservice",
    "accounting-data-exchange",
]


class TokenRecord(BaseModel):
    """Persisted connection / token state for one data service."""

    service_key: DatevServiceKey
    environment: Environment = Environment.SANDBOX
    token_kind: TokenKind = TokenKind.SHORT
    access_token: str | None = None
    refresh_token: str | None = None
    access_expires_at: datetime | None = None
    refresh_expires_at: datetime | None = None
    scopes: list[str] = Field(default_factory=list)
    issued_by_name: str | None = None
    issued_by_email: str | None = None
    bestand: str | None = None  # e.g. 12345-67890 for long RT
    access_confirmed_at: datetime | None = None
    status: ConnectionStatus = ConnectionStatus.DISCONNECTED


class OAuthClientConfig(BaseModel):
    """
    OAuth client settings from the DATEV Developer Portal.

    ``redirect_uri`` MUST be a static absolute URI identical to the portal
    registration. Never construct it dynamically at runtime.
    """

    client_id: str
    client_secret: str
    redirect_uri: str
    environment: Environment = Environment.SANDBOX

    def model_post_init(self, __context: object) -> None:  # pydantic v2
        validate_static_redirect_uri(self.redirect_uri)


def validate_static_redirect_uri(uri: str) -> None:
    """Reject empty, relative, or obviously dynamic redirect URIs."""
    u = (uri or "").strip()
    if not u:
        raise ValueError("redirect_uri is required and must be static")
    if not (u.startswith("https://") or u.startswith("http://localhost") or u.startswith("http://127.0.0.1")):
        raise ValueError(
            "redirect_uri must be an absolute http(s) URI; "
            "use exactly the static value registered in the DATEV Developer Portal"
        )
    # Disallow placeholder patterns that look like runtime templates
    for bad in ("{", "}", "<", ">", "${", "{{"):
        if bad in u:
            raise ValueError(
                "redirect_uri must be static — do not embed templates or dynamic segments"
            )


class AuthorizeSession(BaseModel):
    """Transient PKCE state between authorize and callback."""

    service_key: DatevServiceKey
    code_verifier: str
    state: str
    nonce: str
    scopes: list[str]
    token_kind: TokenKind = TokenKind.SHORT
    bestand: str | None = None
