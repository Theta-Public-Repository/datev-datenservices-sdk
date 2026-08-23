"""End-to-end sandbox login with fresh Playwright profile (no shared cookies)."""

from __future__ import annotations

import asyncio
import os
import sys
from pathlib import Path
from urllib.parse import parse_qs, parse_qsl, urlencode, urlparse, urlunparse

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))

from playwright.async_api import async_playwright

from datev_sdk.models import Environment, OAuthClientConfig, TokenKind
from datev_sdk.oauth import InMemoryTokenStore, OAuthPkceClient
from datev_sdk.services import BuchungsdatenserviceClient
from datev_sdk.status import format_berlin


async def main() -> None:
    user = os.environ.get("DATEV_SANDBOX_USER", "Test6")
    password = os.environ["DATEV_SANDBOX_PASSWORD"]
    config = OAuthClientConfig(
        client_id=os.environ["DATEV_CLIENT_ID"],
        client_secret=os.environ["DATEV_CLIENT_SECRET"],
        redirect_uri=os.environ["DATEV_REDIRECT_URI"],
        environment=Environment.SANDBOX,
    )
    store = InMemoryTokenStore()
    oauth = OAuthPkceClient(config, store)
    url, session = await oauth.start_authorize(
        "buchungsdatenservice", token_kind=TokenKind.SHORT
    )
    # Optional override for isolation tests
    if os.environ.get("DATEV_FORCE_OPENID_ONLY") == "1":
        parts = urlparse(url)
        q = dict(parse_qsl(parts.query, keep_blank_values=True))
        q["scope"] = "openid"
        url = urlunparse(parts._replace(query=urlencode(q)))
        print("FORCE_SCOPE openid")
    print("DISCOVERY_OK authorize_started")
    print("AUTHORIZE_HOST", urlparse(url).hostname)

    async with async_playwright() as p:
        browser = await p.chromium.launch(headless=True)
        context = await browser.new_context()
        page = await context.new_page()
        await page.goto(url, wait_until="networkidle", timeout=90_000)
        await page.wait_for_timeout(1000)
        title = await page.title()
        print("PAGE1_TITLE", title)
        print("PAGE1_URL", page.url)
        content = await page.content()
        if "Server Error" in title or ("Error 500" in content and "Login" not in title):
            print("FAIL early server error on authorize")
            await browser.close()
            return

        # Method chooser: select DATEV-Benutzerkonto
        radio = page.get_by_role("radio", name="DATEV-Benutzerkonto")
        if await radio.count():
            await radio.click()
            next_btn = page.get_by_role("button", name="Next")
            if not await next_btn.count():
                next_btn = page.get_by_role("button", name="Weiter")
            if await next_btn.count():
                await next_btn.click()
            await page.wait_for_selector("#username", timeout=30_000)
            print("METHOD Benutzerkonto selected")

        # Username/password
        await page.wait_for_selector("#username", timeout=30_000)
        print("LOGIN_FORM_TITLE", await page.title())
        await page.fill("#username", user)
        await page.fill("#password", password)
        await page.evaluate(
            """() => {
              const b = document.getElementById('formButton');
              if (b) b.disabled = false;
            }"""
        )

        def on_response(resp):
            u = resp.url
            if "login" in u or "authorize" in u or "token" in u or "callback" in u:
                loc = resp.headers.get("location")
                print("RESP", resp.status, u[:160])
                if loc:
                    print("  LOCATION", loc[:220])

        page.on("response", on_response)

        try:
            async with page.expect_navigation(timeout=90_000):
                await page.click("#formButton")
        except Exception as exc:  # noqa: BLE001
            print("NAV_ERROR", type(exc).__name__, str(exc)[:200])
            print("AFTER_CLICK_URL", page.url)
            print("AFTER_CLICK_TITLE", await page.title())
            print("AFTER_CLICK_BODY", (await page.inner_text("body"))[:300].replace("\n", " | "))
            await browser.close()
            return

        final = page.url
        print("FINAL_URL_HOST", urlparse(final).hostname)
        print("FINAL_PATH", urlparse(final).path)
        print("FINAL_QUERY_KEYS", list(parse_qs(urlparse(final).query).keys()))
        qs = parse_qs(urlparse(final).query)
        code = (qs.get("code") or [None])[0]
        state = (qs.get("state") or [None])[0]
        err = (qs.get("error") or [None])[0]
        print("HAS_CODE", bool(code))
        print("HAS_STATE", bool(state))
        print("OAUTH_ERROR", err)
        print("PAGE_TITLE", await page.title())
        body_snip = (await page.inner_text("body"))[:240].replace("\n", " | ")
        print("BODY_SNIP", body_snip)
        await browser.close()

    if not code or not state:
        print("RESULT FAIL no authorization code")
        return

    oauth._sessions[session.state] = session  # noqa: SLF001
    record = await oauth.complete_callback(code, state)
    record = await oauth.mark_short_connected("buchungsdatenservice")
    print("STATUS", record.status.value)
    print("VALID_UNTIL", format_berlin(record.refresh_expires_at))
    print("ISSUED_BY", record.issued_by_name)
    print("HAS_ACCESS", bool(record.access_token))
    print("HAS_REFRESH", bool(record.refresh_token))

    svc = BuchungsdatenserviceClient(record, config.client_id)
    try:
        clients = await svc.list_clients()
        print("LIST_CLIENTS_OK", True)
        if isinstance(clients, list):
            print("LIST_CLIENTS_COUNT", len(clients))
        elif isinstance(clients, dict):
            print("LIST_CLIENTS_KEYS", list(clients.keys())[:8])
    except Exception as exc:  # noqa: BLE001
        print("LIST_CLIENTS_OK", False)
        print("LIST_CLIENTS_ERROR", type(exc).__name__, str(exc)[:250])

    disc = await oauth.disconnect("buchungsdatenservice")
    print("DISCONNECT", disc)
    print("RESULT OK")


if __name__ == "__main__":
    asyncio.run(main())
