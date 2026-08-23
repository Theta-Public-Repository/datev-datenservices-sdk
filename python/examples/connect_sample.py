"""Interactive connect sample — placeholders via env (DATEV Developer Portal)."""

from __future__ import annotations

import asyncio
import os
from http.server import BaseHTTPRequestHandler, HTTPServer
from threading import Thread
from urllib.parse import parse_qs, urlparse

from datev_sdk.catalog import TOKREVUI_URL
from datev_sdk.models import Environment, OAuthClientConfig, TokenKind
from datev_sdk.oauth import InMemoryTokenStore, OAuthPkceClient
from datev_sdk.services import BuchungsdatenserviceClient
from datev_sdk.status import format_berlin, humanize_remaining


class _Handler(BaseHTTPRequestHandler):
    code: str | None = None
    state: str | None = None

    def do_GET(self):  # noqa: N802
        q = parse_qs(urlparse(self.path).query)
        _Handler.code = (q.get("code") or [None])[0]
        _Handler.state = (q.get("state") or [None])[0]
        self.send_response(200)
        self.end_headers()
        self.wfile.write(b"OK — you can close this window.")

    def log_message(self, *_args):
        return


async def main() -> None:
    # Fill from DATEV Developer Portal — never commit real values.
    client_id = os.environ["DATEV_CLIENT_ID"]
    client_secret = os.environ["DATEV_CLIENT_SECRET"]
    # Static redirect URI — must match the portal registration exactly.
    redirect = os.environ["DATEV_REDIRECT_URI"]
    env = Environment(os.environ.get("DATEV_ENVIRONMENT", "sandbox"))
    service = os.environ.get("DATEV_SERVICE", "buchungsdatenservice")

    config = OAuthClientConfig(
        client_id=client_id,
        client_secret=client_secret,
        redirect_uri=redirect,
        environment=env,
    )
    oauth = OAuthPkceClient(config, InMemoryTokenStore())
    # Short-lived token first. Bestand is unknown here — list clients after connect
    # (or read from your own app settings) before requesting a long-lived token.
    url, _session = await oauth.start_authorize(service, token_kind=TokenKind.SHORT)  # type: ignore[arg-type]
    print("Open in browser:\n", url)
    print("Manage tokens at:", TOKREVUI_URL)

    parsed = urlparse(redirect)
    server = HTTPServer((parsed.hostname or "localhost", parsed.port or 8765), _Handler)
    Thread(target=server.handle_request, daemon=True).start()

    while _Handler.code is None:
        await asyncio.sleep(0.2)

    record = await oauth.complete_callback(_Handler.code, _Handler.state or "")
    record = await oauth.mark_short_connected(service)  # type: ignore[arg-type]

    print("Status:", record.status.value)
    print("Valid until:", format_berlin(record.refresh_expires_at), humanize_remaining(record.refresh_expires_at))
    print("Authorised by:", record.issued_by_name)

    svc = BuchungsdatenserviceClient(record, client_id)
    clients = await svc.list_clients()
    print("Clients returned:", len(clients))
    print(
        "Pick a Bestand in your host app (from this list or settings), "
        "then re-authorize with TokenKind.LONG + bestand if you need offline_access."
    )

    result = await oauth.disconnect(service)  # type: ignore[arg-type]
    print("Disconnect:", result)


if __name__ == "__main__":
    asyncio.run(main())
