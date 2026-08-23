# DATEV Data Services SDK

Developer libraries (**Python** and **C#**) for integrating DATEV cloud data services
via OAuth 2.0 / OpenID Connect with PKCE — extracted from a production-grade
connection flow (authorization code, revoke, UserInfo, rights check, technical HTTP log).

> No multi-tenant UI. You bring your own OAuth client credentials
> (DATEV app registration). No secrets are stored in this repository.

## Included data services

| Service | Official name | Core APIs |
|---------|---------------|-----------|
| [buchungsdatenservice](services/buchungsdatenservice/README.en.md) | Buchungsdatenservice | accounting:extf-files, clients |
| [belegbilderservice](services/belegbilderservice/README.en.md) | Belegbilderservice | accounting:documents, clients |
| [rechnungsdatenservice](services/rechnungsdatenservice/README.en.md) | Rechnungsdatenservice 1.0 | accounting:dxso-jobs, clients |
| [accounting-data-exchange](services/accounting-data-exchange/README.en.md) | Accounting Data Exchange | accounting:data-exchange, clients |

Each folder under `services/` has **README.md** (German) and **README.en.md** (English).

## Quick start

1. Register an OAuth app with DATEV (sandbox recommended).
2. Copy `.env.example` to `.env` and set client id/secret/redirect URI.
3. Python: see `python/README.md` — or C#: see `csharp/README.md`.
4. Sample: Connect → list clients → Disconnect (including `POST /revoke`).

German overview: [README.md](README.md)

## Architecture

```
App ──► OAuthPkceClient ──► Discovery / Token / Revoke / UserInfo
  └──► ServiceClient ──► DATEV REST (+ redacted HTTP tech log)
         └── TokenStore (InMemory | File)
```

Shared rules (DATEV cloud integration interface requirements):

- Authorization Code Flow **with PKCE** (`S256`), fresh `state`/`nonce` (≥ 20 chars)
- `enableWindowsSso=true`
- Token exchange with **HTTP Basic** (client credentials)
- Refresh tokens are **single-use** — persist the rotated RT, never replay
- Disconnect: call `POST /revoke` first (`token_type_hint=refresh_token`), then delete locally
- Long-lived tokens: `offline_access` + `datev:iam:client:<consultant>-<client>`; rights check `GET …/clients/{client-id}`
- Status: connected / expires soon (&lt; 24 h) / disconnected
- Technical log: **never** Authorization header, tokens, or client secret
- Connected apps UI: https://apps.datev.de/tokrevui

## License

MIT — see [LICENSE](LICENSE).

DATEV® is a trademark of DATEV eG. This SDK is not official DATEV software.
