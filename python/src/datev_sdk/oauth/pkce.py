from __future__ import annotations

import base64
import hashlib
import secrets
from typing import Any


MIN_STATE_NONCE_LENGTH = 20


def _b64url(data: bytes) -> str:
    return base64.urlsafe_b64encode(data).rstrip(b"=").decode("ascii")


def generate_code_verifier(length: int = 64) -> str:
    if length < 43 or length > 128:
        raise ValueError("PKCE code_verifier length must be 43..128")
    # urlsafe tokens are valid verifier charset
    return secrets.token_urlsafe(length)[:length]


def code_challenge_s256(verifier: str) -> str:
    digest = hashlib.sha256(verifier.encode("ascii")).digest()
    return _b64url(digest)


def generate_nonce() -> str:
    nonce = _b64url(secrets.token_bytes(24))
    if len(nonce) < MIN_STATE_NONCE_LENGTH:
        raise RuntimeError("generated nonce shorter than DATEV minimum")
    return nonce


def generate_state() -> str:
    state = _b64url(secrets.token_bytes(24))
    if len(state) < MIN_STATE_NONCE_LENGTH:
        raise RuntimeError("generated state shorter than DATEV minimum")
    return state


def basic_auth_header(client_id: str, client_secret: str) -> str:
    raw = f"{client_id}:{client_secret}".encode("utf-8")
    return "Basic " + base64.b64encode(raw).decode("ascii")


def redact_headers(headers: dict[str, Any] | None) -> dict[str, str]:
    if not headers:
        return {}
    out: dict[str, str] = {}
    for k, v in headers.items():
        key = str(k)
        if key.lower() == "authorization":
            out[key] = "[REDACTED]"
        else:
            out[key] = str(v)
    return out


def looks_like_secret(value: str) -> bool:
    lower = value.lower()
    return any(
        x in lower
        for x in ("bearer ", "eyj", "refresh_token", "access_token", "client_secret")
    )
