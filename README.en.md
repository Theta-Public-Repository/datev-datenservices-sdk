# DATEV Data Services SDK

Standalone developer libraries for teams that want to connect a DATEV cloud
data service inside **their own application**. The SDK covers OAuth 2.0 /
OpenID Connect with PKCE, token revoke, UserInfo, rights checks, and typical
API calls — with **no dependency on any particular business platform**.

> **Placeholders only in this repository.** Every developer supplies their own
> client id, client secret, and redirect URI — exactly as registered in the
> **DATEV Developer Portal**. Never commit real secrets.

## Languages

| Language | Folder | Start here |
|----------|--------|------------|
| Python | [python/](python/README.md) | `pip install -e ".[dev]"` |
| C# / .NET | [csharp/](csharp/README.md) | `dotnet test` |
| Java 17+ | [java/](java/README.md) | `mvn test` |
| TypeScript / JavaScript | [typescript/](typescript/README.md) | `npm test` |
| C++17 (+ C API) | [cpp/](cpp/README.md) | CMake + WinHTTP (Windows) / libcurl |

That covers the usual stacks: backend (Python, Java, C#), web (TypeScript),
and native apps (C++, or plain C via `datev_c.h`).

## Included data services

| Service | Official name | Core APIs |
|---------|---------------|-----------|
| [buchungsdatenservice](services/buchungsdatenservice/README.en.md) | Buchungsdatenservice | accounting:extf-files, clients |
| [belegbilderservice](services/belegbilderservice/README.en.md) | Belegbilderservice | accounting:documents, clients |
| [rechnungsdatenservice](services/rechnungsdatenservice/README.en.md) | Rechnungsdatenservice 1.0 | accounting:dxso-jobs, clients |
| [accounting-data-exchange](services/accounting-data-exchange/README.en.md) | Accounting Data Exchange | accounting:data-exchange, clients |

Each folder under `services/` has **README.md** (German) and **README.en.md** (English).

## Quick start

1. Register an OAuth app in the DATEV Developer Portal (sandbox recommended).
2. Register a **fixed, static redirect URI** there (must not be built or changed
   at runtime — the SDK config must use the exact same URI).
3. Copy `.env.example` to `.env` and replace **placeholders** with your values.
4. Pick a language (table above) and follow that README.
5. Sample: Connect → list clients → Disconnect (including `POST /revoke`).

German overview: [README.md](README.md)

## Configuration (per developer / environment)

| Variable | Meaning |
|----------|---------|
| `DATEV_CLIENT_ID` | Client id from the Developer Portal |
| `DATEV_CLIENT_SECRET` | Client secret from the Developer Portal |
| `DATEV_REDIRECT_URI` | **Static** redirect URI, identical to the portal registration |
| `DATEV_ENVIRONMENT` | `sandbox` or `production` |

**Client / Datenbestand** (`<consultant>-<client>`): belongs to each end customer
and is **not** known here. Your host application discovers it (e.g. via
`GET …/clients` after connect, or via your own settings UI) and only then passes
it into the SDK (e.g. for long-lived tokens with `datev:iam:client:…`).

## Architecture

```
Your app ──► OAuthPkceClient ──► Discovery / Token / Revoke / UserInfo
         └──► ServiceClient ──► DATEV REST (+ redacted HTTP tech log)
                └── TokenStore (InMemory | File)
```

Key rules (DATEV cloud integration interface requirements):

- Authorization Code Flow **with PKCE** (`S256`), fresh `state`/`nonce` (≥ 20 chars)
- `enableWindowsSso=true`
- Token exchange with **HTTP Basic** (client credentials)
- **Redirect URI is always static** (config = portal entry, never dynamic)
- Refresh tokens are **single-use** — persist the rotated RT, never replay
- Disconnect: call `POST /revoke` first (`token_type_hint=refresh_token`), then delete locally
- Long-lived tokens only once the Bestand is known: `offline_access` +
  `datev:iam:client:<Bestand>`; then rights check `GET …/clients/{client-id}`
- Status: connected / expires soon (&lt; 24 h) / disconnected
- Technical log: **never** Authorization header, tokens, or client secret
- Connected apps UI: https://apps.datev.de/tokrevui

## Folder layout

- `python/` — package `datev_sdk`
- `csharp/` — solution `Datev.Sdk`
- `java/` — Maven `de.datev.sdk:datev-sdk`
- `typescript/` — npm package `datev-sdk`
- `cpp/` — CMake library + C header
- `docs/` — OAuth and HTTP log docs (DE/EN)
- `services/` — per–data-service READMEs

## License

MIT — see [LICENSE](LICENSE).

DATEV® is a trademark of DATEV eG. This SDK is not official DATEV software.
