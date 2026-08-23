from __future__ import annotations

from datetime import datetime, timedelta, timezone

from datev_sdk.oauth.pkce import (
    code_challenge_s256,
    generate_code_verifier,
    generate_nonce,
    generate_state,
    redact_headers,
)
from datev_sdk.status import derive_status, format_berlin, humanize_remaining
from datev_sdk.models import ConnectionStatus


def test_pkce_lengths():
    v = generate_code_verifier(64)
    assert 43 <= len(v) <= 128
    c = code_challenge_s256(v)
    assert len(c) >= 40
    assert len(generate_state()) >= 20
    assert len(generate_nonce()) >= 20


def test_redact_authorization():
    h = redact_headers({"Authorization": "Bearer secret-token", "X-DATEV-Client-Id": "abc"})
    assert h["Authorization"] == "[REDACTED]"
    assert h["X-DATEV-Client-Id"] == "abc"


def test_derive_status_boundaries():
    now = datetime(2026, 7, 29, 12, 0, tzinfo=timezone.utc)
    assert (
        derive_status(False, None, True, now=now) == ConnectionStatus.DISCONNECTED
    )
    assert (
        derive_status(True, None, False, now=now) == ConnectionStatus.DISCONNECTED
    )
    far = now + timedelta(days=10)
    assert derive_status(True, far, True, now=now) == ConnectionStatus.CONNECTED
    soon = now + timedelta(hours=6)
    assert derive_status(True, soon, True, now=now) == ConnectionStatus.EXPIRING
    past = now - timedelta(minutes=1)
    assert derive_status(True, past, True, now=now) == ConnectionStatus.DISCONNECTED


def test_format_berlin():
    # 2026-03-14 08:42 UTC = 09:42 Europe/Berlin (CET+1 in March before DST? 
    # March 14 2026 is after DST start in EU (last Sunday March) — DST starts 29 Mar 2026
    # so March 14 is still CET = UTC+1
    dt = datetime(2026, 3, 14, 8, 42, tzinfo=timezone.utc)
    assert format_berlin(dt) == "14.03.2026 09:42"


def test_humanize():
    now = datetime(2026, 1, 1, tzinfo=timezone.utc)
    later = now + timedelta(hours=6, minutes=12)
    assert "6 h" in humanize_remaining(later, now=now)


def test_redirect_uri_must_be_static():
    import pytest
    from datev_sdk.models import OAuthClientConfig

    OAuthClientConfig(
        client_id="id",
        client_secret="s",
        redirect_uri="http://localhost:8765/callback",
    )
    with pytest.raises(ValueError, match="static"):
        OAuthClientConfig(
            client_id="id",
            client_secret="s",
            redirect_uri="https://app.example/{tenant}/cb",
        )
