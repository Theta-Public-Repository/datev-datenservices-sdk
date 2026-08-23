"""
Live sandbox OAuth smoke test — credentials from env, never committed.
Usage (PowerShell):
  $env:DATEV_CLIENT_ID=...
  $env:DATEV_CLIENT_SECRET=...
  $env:DATEV_REDIRECT_URI=https://kanzleiportal.online/api/datev/callback
  python examples/sandbox_login_smoke.py --phase start
  # then browser login; then:
  python examples/sandbox_login_smoke.py --phase finish --code ... --state ...
"""

from __future__ import annotations

import argparse
import asyncio
import json
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))

from datev_sdk.models import Environment, OAuthClientConfig, TokenKind
from datev_sdk.oauth import InMemoryTokenStore, OAuthPkceClient
from datev_sdk.services import BuchungsdatenserviceClient
from datev_sdk.status import format_berlin

SESSION_FILE = Path(__file__).resolve().parent / ".sandbox_oauth_session.json"


def _config() -> OAuthClientConfig:
    return OAuthClientConfig(
        client_id=os.environ["DATEV_CLIENT_ID"],
        client_secret=os.environ["DATEV_CLIENT_SECRET"],
        redirect_uri=os.environ["DATEV_REDIRECT_URI"],
        environment=Environment.SANDBOX,
    )


async def phase_start() -> None:
    oauth = OAuthPkceClient(_config(), InMemoryTokenStore())
    url, session = await oauth.start_authorize(
        "buchungsdatenservice",
        token_kind=TokenKind.SHORT,
    )
    # Persist session fields needed for callback (in-memory client won't survive process exit)
    SESSION_FILE.write_text(
        json.dumps(
            {
                "authorize_url": url,
                "code_verifier": session.code_verifier,
                "state": session.state,
                "nonce": session.nonce,
                "scopes": session.scopes,
                "service_key": session.service_key,
                "token_kind": session.token_kind.value,
            },
            indent=2,
        ),
        encoding="utf-8",
    )
    print("AUTHORIZE_URL=")
    print(url)
    print("STATE=" + session.state)
    print(f"SESSION_FILE={SESSION_FILE}")


async def phase_finish(code: str, state: str) -> None:
    data = json.loads(SESSION_FILE.read_text(encoding="utf-8"))
    if state != data["state"]:
        raise SystemExit(f"state mismatch: got={state!r} expected={data['state']!r}")

    config = _config()
    store = InMemoryTokenStore()
    oauth = OAuthPkceClient(config, store)

    # Re-inject AuthorizeSession into client
    from datev_sdk.models import AuthorizeSession, TokenKind as TK

    sess = AuthorizeSession(
        service_key=data["service_key"],
        code_verifier=data["code_verifier"],
        state=data["state"],
        nonce=data["nonce"],
        scopes=data["scopes"],
        token_kind=TK(data["token_kind"]),
    )
    oauth._sessions[sess.state] = sess  # noqa: SLF001 — smoke test only

    record = await oauth.complete_callback(code, state)
    record = await oauth.mark_short_connected("buchungsdatenservice")

    print("STATUS=", record.status.value)
    print("VALID_UNTIL=", format_berlin(record.refresh_expires_at))
    print("ISSUED_BY=", record.issued_by_name)
    print("SCOPES=", ",".join(record.scopes))
    print("HAS_ACCESS=", bool(record.access_token))
    print("HAS_REFRESH=", bool(record.refresh_token))

    svc = BuchungsdatenserviceClient(record, config.client_id)
    try:
        clients = await svc.list_clients()
        print("LIST_CLIENTS_OK=", True)
        print("LIST_CLIENTS_TYPE=", type(clients).__name__)
        if isinstance(clients, list):
            print("LIST_CLIENTS_COUNT=", len(clients))
        elif isinstance(clients, dict):
            print("LIST_CLIENTS_KEYS=", ",".join(list(clients.keys())[:12]))
    except Exception as exc:  # noqa: BLE001
        print("LIST_CLIENTS_OK=", False)
        print("LIST_CLIENTS_ERROR=", type(exc).__name__, str(exc)[:300])

    disc = await oauth.disconnect("buchungsdatenservice")
    print("DISCONNECT=", disc)

    try:
        SESSION_FILE.unlink(missing_ok=True)
    except OSError:
        pass


async def phase_discovery() -> None:
    oauth = OAuthPkceClient(_config(), InMemoryTokenStore())
    disc = await oauth.discovery()
    print("ISSUER=", disc.issuer)
    print("AUTHORIZATION=", disc.authorization_endpoint)
    print("TOKEN=", disc.token_endpoint)
    print("REVOKE=", disc.revocation_endpoint)
    print("USERINFO=", disc.userinfo_endpoint)


def main() -> None:
    p = argparse.ArgumentParser()
    p.add_argument("--phase", choices=["discovery", "start", "finish"], required=True)
    p.add_argument("--code")
    p.add_argument("--state")
    args = p.parse_args()
    if args.phase == "discovery":
        asyncio.run(phase_discovery())
    elif args.phase == "start":
        asyncio.run(phase_start())
    else:
        if not args.code or not args.state:
            raise SystemExit("--code and --state required for finish")
        asyncio.run(phase_finish(args.code, args.state))


if __name__ == "__main__":
    main()
