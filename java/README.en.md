# Java SDK (`datev-sdk`)

Standalone library for teams that want to connect a DATEV cloud data service
from **their own Java application**. Same behaviour as the Python and C# SDKs:
OAuth with PKCE, token revoke, userinfo, status traffic light, and the usual
API calls.

Java 17+, Maven, no Spring required. License: MIT.

## Build & tests

```bash
cd java
mvn test
```

## What you need from the Developer Portal

In the DATEV Developer Portal you register your app and take these values from there:

| Placeholder | Meaning |
|-------------|---------|
| `DATEV_CLIENT_ID` | Client ID from the app registration |
| `DATEV_CLIENT_SECRET` | Client secret |
| `DATEV_REDIRECT_URI` | **Static** redirect URI — must match the portal entry character for character |

Those are **your** placeholders. This repo does not ship real secrets. Keep them
local (e.g. environment variables) and do not commit them.

### Why “static” redirect URI?

DATEV expects the redirect URI in the registration and in the token request to be
**literally identical**. Building it at runtime (`https://app/{tenant}/cb`) or
embedding `{…}` templates will fail — the SDK rejects that on purpose.
`https://…` or `http://localhost` / `http://127.0.0.1` for local samples is fine.

### Bestand (consultant/client number)

The data inventory (`12345-67890`) belongs to the customer and is **not** known
to the SDK. After connecting, obtain it via `GET …/clients` (or your own settings)
and only then pass it when you need a **long-lived token**
(`offline_access` + `datev:iam:client:<Bestand>`).

## Minimal example

```java
import de.datev.sdk.*;
import de.datev.sdk.oauth.*;

var config = new OAuthClientConfig(
    System.getenv("DATEV_CLIENT_ID"),
    System.getenv("DATEV_CLIENT_SECRET"),
    System.getenv("DATEV_REDIRECT_URI"),   // must match the portal 1:1
    Environment.SANDBOX);

try (var oauth = new OAuthPkceClient(config, new InMemoryTokenStore())) {
  var start = oauth.startAuthorize("buchungsdatenservice"); // SHORT first
  System.out.println("Open in browser:\n" + start.url());

  // After redirect: code + state from the callback URL
  // TokenRecord record = oauth.completeCallback(code, state);
  // record = oauth.markShortConnected("buchungsdatenservice");

  // Pick a Bestand from GET /clients, then re-authorize with TokenKind.LONG + bestand if needed
  // Manage tokens: https://apps.datev.de/tokrevui
}
```

A slightly fuller sketch lives in `examples/ConnectSample.java`
(commented sample — copy into your project and put the JAR on the classpath).

## Included services

| Key | Official name | Typical calls |
|-----|---------------|---------------|
| `buchungsdatenservice` | Buchungsdatenservice | `listClients`, `importExtf`, `getExtfJob` |
| `belegbilderservice` | Belegbilderservice | `uploadDocument` |
| `rechnungsdatenservice` | Rechnungsdatenservice 1.0 | `createDxsoJob`, `getDxsoJob` |
| `accounting-data-exchange` | Accounting Data Exchange | `startExport`, `getJob` |

Sandbox hosts (excerpt): token/revoke/userinfo on `sandbox-api.datev.de`,
clients/EXTF/documents/DXSO/exchange on the respective
`accounting-*.api.datev.de/platform-sandbox/…` URLs.

## Package layout

- `de.datev.sdk` — catalog, models, status
- `de.datev.sdk.oauth` — PKCE, discovery, `OAuthPkceClient`, `InMemoryTokenStore`
- `de.datev.sdk.http` — `DatevHttpClient` (Bearer, `X-DATEV-Client-Id`, redacted log)
- `de.datev.sdk.services` — service clients

Deutsch: [README.md](README.md)
