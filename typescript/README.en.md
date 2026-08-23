# TypeScript SDK (`datev-sdk`)

Standalone library for teams wiring a DATEV cloud data service into **their own
app**. Works on **Node 18+** and modern browsers that provide `fetch` and Web
Crypto.

> **Placeholders only.** Put your own client id, secret, and redirect URI —
> exactly as registered in the **DATEV Developer Portal**. Never commit real
> secrets.

Deutsch: [README.md](README.md)

## Setup

```bash
cd typescript
npm install
npm test
npm run build
```

After build: `import { … } from 'datev-sdk'`.

## Minimal connect

```ts
import {
  OAuthPkceClient,
  InMemoryTokenStore,
} from 'datev-sdk';

const oauth = new OAuthPkceClient(
  {
    clientId: 'YOUR_CLIENT_ID',
    clientSecret: 'YOUR_CLIENT_SECRET',
    // Must match the static portal registration 1:1 — never assemble at runtime
    redirectUri: 'http://localhost:8765/callback',
    environment: 'sandbox',
  },
  new InMemoryTokenStore(),
);

const { url, session } = await oauth.startAuthorize('buchungsdatenservice');
// Open url → callback with code + state:
// const record = await oauth.completeCallback(code, state);
// await oauth.markShortConnected('buchungsdatenservice');
```

Long-lived tokens need the customer **Bestand**
(`<consultantNumber>-<clientNumber>`). That is not a global SDK secret — your
host app discovers it after connect (e.g. `GET …/clients`) or from your own
settings:

```ts
const { url } = await oauth.startAuthorize('buchungsdatenservice', {
  tokenKind: 'long',
  bestand: '12345-67890', // from your app / clients API
});
// Then: confirmAccessRights(serviceKey, clientId)
```

## What’s inside

| Area | Content |
|------|---------|
| Catalog | Four data services, scopes, sandbox/production hosts (`platform` / `platform-sandbox`) |
| OAuth | PKCE S256, `state`/`nonce` ≥ 20, `enableWindowsSso=true`, token exchange with HTTP Basic |
| Disconnect | `POST /revoke` first, then local delete |
| Status | connected / expiring (&lt; 24 h) / disconnected; Berlin time `dd.MM.yyyy HH:mm` |
| HTTP | Tech log with Authorization redacted |
| Services | Buchungsdatenservice, Belegbilderservice, Rechnungsdatenservice 1.0, Accounting Data Exchange |

Node-only file store (samples):

```ts
import { FileTokenStore } from 'datev-sdk/node';
```

## Hard rules (short)

- Redirect URI is **static** (config = portal). No templates, no `{tenant}`
  paths at runtime.
- Refresh tokens are **single-use** — store the new RT, drop the old one.
- Revoke connected apps: https://apps.datev.de/tokrevui

## License

MIT. DATEV® is a trademark of DATEV eG. This SDK is not official DATEV software.
