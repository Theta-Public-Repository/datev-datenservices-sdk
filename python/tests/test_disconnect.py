"""Revoke-then-delete ordering for disconnect."""

from __future__ import annotations

from datetime import datetime, timezone
from unittest.mock import AsyncMock, MagicMock, patch

import pytest

from datev_sdk.models import Environment, OAuthClientConfig, TokenRecord
from datev_sdk.oauth.client import OAuthPkceClient
from datev_sdk.oauth.discovery import DiscoveryDocument
from datev_sdk.oauth.token_store import InMemoryTokenStore


@pytest.mark.asyncio
async def test_disconnect_revokes_then_deletes():
    store = InMemoryTokenStore()
    store.save(
        TokenRecord(
            service_key="buchungsdatenservice",
            environment=Environment.SANDBOX,
            refresh_token="rt-secret",
            access_token="at",
        )
    )
    config = OAuthClientConfig(
        client_id="id",
        client_secret="secret",
        redirect_uri="http://localhost/cb",
    )
    oauth = OAuthPkceClient(config, store)
    disc = DiscoveryDocument(
        issuer="https://example",
        authorization_endpoint="https://example/a",
        token_endpoint="https://example/t",
        revocation_endpoint="https://example/r",
        userinfo_endpoint="https://example/u",
    )
    order: list[str] = []

    async def revoke(*_a, **_k):
        order.append("revoke")

    def delete(key):
        order.append("delete")
        InMemoryTokenStore.delete(store, key)

    with (
        patch.object(oauth, "discovery", AsyncMock(return_value=disc)),
        patch.object(oauth, "_revoke_raw", side_effect=revoke),
        patch.object(store, "delete", side_effect=delete),
    ):
        result = await oauth.disconnect("buchungsdatenservice")

    assert result["revoked"] is True
    assert result["deleted"] is True
    assert order == ["revoke", "delete"]


@pytest.mark.asyncio
async def test_disconnect_deletes_even_if_revoke_fails():
    store = InMemoryTokenStore()
    store.save(
        TokenRecord(
            service_key="buchungsdatenservice",
            refresh_token="rt-secret",
            access_token="at",
        )
    )
    oauth = OAuthPkceClient(
        OAuthClientConfig(client_id="id", client_secret="s", redirect_uri="http://localhost/cb"),
        store,
    )
    disc = DiscoveryDocument(
        issuer="i",
        authorization_endpoint="a",
        token_endpoint="t",
        revocation_endpoint="r",
        userinfo_endpoint="u",
    )

    async def revoke_fail(*_a, **_k):
        raise RuntimeError("revoke failed: HTTP 500")

    with (
        patch.object(oauth, "discovery", AsyncMock(return_value=disc)),
        patch.object(oauth, "_revoke_raw", side_effect=revoke_fail),
    ):
        result = await oauth.disconnect("buchungsdatenservice")

    assert result["revoked"] is False
    assert result["deleted"] is True
    assert result["error"]
    assert store.get("buchungsdatenservice") is None
