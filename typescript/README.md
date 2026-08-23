# TypeScript SDK (`datev-sdk`)

Eigenständige Bibliothek für Teams, die in **ihrer eigenen App** einen
DATEV-Cloud-Datenservice anbinden möchten. Läuft unter **Node 18+** und in
modernen Browsern, solange `fetch` und Web Crypto vorhanden sind.

> **Nur Platzhalter hier.** Client-ID, Client-Secret und Redirect-URI trägst du
> selbst ein — genau so, wie sie im **DATEV Developer Portal** für deine
> App-Registrierung stehen. Keine echten Secrets committen.

English: [README.en.md](README.en.md)

## Installation

```bash
cd typescript
npm install
npm test
npm run build
```

Nach dem Build: `import { … } from 'datev-sdk'`.

## Minimal verbinden

```ts
import {
  OAuthPkceClient,
  InMemoryTokenStore,
} from 'datev-sdk';

const oauth = new OAuthPkceClient(
  {
    clientId: 'YOUR_CLIENT_ID',
    clientSecret: 'YOUR_CLIENT_SECRET',
    // Muss 1:1 der festen URI aus dem Portal entsprechen — nie zur Laufzeit bauen
    redirectUri: 'http://localhost:8765/callback',
    environment: 'sandbox',
  },
  new InMemoryTokenStore(),
);

const { url, session } = await oauth.startAuthorize('buchungsdatenservice');
// Browser öffnen → Callback mit code + state:
// const record = await oauth.completeCallback(code, state);
// await oauth.markShortConnected('buchungsdatenservice');
```

Für Langzeit-Token brauchst du den **Datenbestand**
(`<Beraternummer>-<Mandantennummer>`). Den liefert DATEV nicht als globales
SDK-Geheimnis — deine App holt ihn z. B. nach dem ersten Connect über
`GET …/clients` oder aus eigenen Einstellungen:

```ts
const { url } = await oauth.startAuthorize('buchungsdatenservice', {
  tokenKind: 'long',
  bestand: '12345-67890', // aus deiner App / Clients-API
});
// Danach: confirmAccessRights(serviceKey, clientId)
```

## Was drin steckt

| Bereich | Inhalt |
|---------|--------|
| Katalog | Vier Datenservices, Scopes, Sandbox-/Produktiv-Hosts (`platform` / `platform-sandbox`) |
| OAuth | PKCE S256, `state`/`nonce` ≥ 20, `enableWindowsSso=true`, Token-Exchange mit HTTP Basic |
| Trennen | Zuerst `POST /revoke`, dann lokal löschen |
| Status | Ampel verbunden / läuft bald ab (&lt; 24 h) / getrennt, Berlin-Zeit `dd.MM.yyyy HH:mm` |
| HTTP | Tech-Log ohne Authorization-Header |
| Services | Buchungsdaten, Belegbilder, Rechnungsdaten 1.0, Accounting Data Exchange |

Node-only Dateispeicher (Samples):

```ts
import { FileTokenStore } from 'datev-sdk/node';
```

## Harte Regeln (kurz)

- Redirect-URI ist **statisch** (Config = Portal). Keine Templates, keine
  `{tenant}`-Pfade zur Laufzeit.
- Refresh-Tokens sind **einmalig** — neues RT speichern, altes wegwerfen.
- Verbundene Anwendungen widerrufen: https://apps.datev.de/tokrevui

## Lizenz

MIT. DATEV® ist eine Marke der DATEV eG. Dieses SDK ist keine offizielle
DATEV-Software.
