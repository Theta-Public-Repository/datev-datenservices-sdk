# Java SDK (`datev-sdk`)

Eigenständige Bibliothek für Teams, die in **ihrer eigenen Java-Anwendung** einen
DATEV-Cloud-Datenservice anbinden wollen. Gleiches Verhalten wie die Python- und
C#-SDKs: OAuth mit PKCE, Token-Revoke, UserInfo, Status-Ampel und die üblichen
API-Aufrufe.

Java 17+, Maven, kein Spring nötig. Lizenz: MIT.

## Build & Tests

```bash
cd java
mvn test
```

## Was du aus dem Developer Portal brauchst

Im DATEV Developer Portal legst du deine App an und trägst dort ein:

| Platzhalter | Bedeutung |
|-------------|-----------|
| `DATEV_CLIENT_ID` | Client-ID der App-Registrierung |
| `DATEV_CLIENT_SECRET` | Client-Secret |
| `DATEV_REDIRECT_URI` | **Statische** Redirect-URI — exakt dieselbe Zeichenkette wie im Portal |

Diese Werte sind **deine** Platzhalter. In diesem Repo liegen keine echten Secrets.
Kopiere sie lokal (z. B. Umgebungsvariablen) und committe sie nicht.

### Warum „statische“ Redirect-URI?

DATEV erwartet, dass die Redirect-URI in der Registrierung und im Token-Request
**buchstäblich gleich** sind. Zur Laufzeit zusammenbauen (`https://app/{tenant}/cb`)
oder Templates mit `{…}` gehen schief — das SDK lehnt so etwas absichtlich ab.
`https://…` oder `http://localhost` / `http://127.0.0.1` für lokale Samples sind ok.

### Bestand (Berater-/Mandantennummer)

Der Datenbestand (`12345-67890`) gehört dem jeweiligen Kunden und ist dem SDK
**nicht** bekannt. Nach dem Verbinden holst du ihn z. B. über `GET …/clients`
(oder aus deiner eigenen Einstellung) und übergibst ihn erst dann, wenn du ein
**Langzeit-Token** brauchst (`offline_access` + `datev:iam:client:<Bestand>`).

## Minimalbeispiel

```java
import de.datev.sdk.*;
import de.datev.sdk.oauth.*;

var config = new OAuthClientConfig(
    System.getenv("DATEV_CLIENT_ID"),
    System.getenv("DATEV_CLIENT_SECRET"),
    System.getenv("DATEV_REDIRECT_URI"),   // muss 1:1 zum Portal passen
    Environment.SANDBOX);

try (var oauth = new OAuthPkceClient(config, new InMemoryTokenStore())) {
  var start = oauth.startAuthorize("buchungsdatenservice"); // SHORT zuerst
  System.out.println("Browser öffnen:\n" + start.url());

  // Nach dem Redirect: code + state aus der Callback-URL
  // TokenRecord record = oauth.completeCallback(code, state);
  // record = oauth.markShortConnected("buchungsdatenservice");

  // Bestand aus GET /clients wählen, dann ggf. erneut mit TokenKind.LONG + bestand
  // Token-Verwaltung: https://apps.datev.de/tokrevui
}
```

Ein etwas vollständigeres Skript liegt unter `examples/ConnectSample.java`
(Kommentarblock — zum Ausführen in dein Projekt kopieren und Klassenpfad setzen).

## Enthaltene Services

| Key | Offizieller Name | Typische Aufrufe |
|-----|------------------|------------------|
| `buchungsdatenservice` | Buchungsdatenservice | `listClients`, `importExtf`, `getExtfJob` |
| `belegbilderservice` | Belegbilderservice | `uploadDocument` |
| `rechnungsdatenservice` | Rechnungsdatenservice 1.0 | `createDxsoJob`, `getDxsoJob` |
| `accounting-data-exchange` | Accounting Data Exchange | `startExport`, `getJob` |

Sandbox-Hosts (Auszug): Token/Revoke/Userinfo unter `sandbox-api.datev.de`,
Clients/EXTF/Documents/DXSO/Exchange unter den jeweiligen
`accounting-*.api.datev.de/platform-sandbox/…`-URLs.

## Paketstruktur

- `de.datev.sdk` — Katalog, Modelle, Status
- `de.datev.sdk.oauth` — PKCE, Discovery, `OAuthPkceClient`, `InMemoryTokenStore`
- `de.datev.sdk.http` — `DatevHttpClient` (Bearer, `X-DATEV-Client-Id`, redacted Log)
- `de.datev.sdk.services` — Fach-Clients

English: [README.en.md](README.en.md)
