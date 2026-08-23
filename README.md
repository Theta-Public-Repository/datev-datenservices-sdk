# DATEV Datenservices SDK

Eigenständige Entwicklerbibliotheken für Teams, die in **ihrer eigenen Anwendung**
einen DATEV-Cloud-Datenservice anbinden möchten. Das SDK kapselt OAuth 2.0 /
OpenID Connect mit PKCE, Token-Revoke, UserInfo, Rechtecheck und typische
API-Aufrufe — ohne Bezug zu einer bestimmten Geschäftssoftware oder Plattform.

> **Nur Platzhalter in diesem Repo.** Client-ID, Client-Secret und Redirect-URI
> trägt jeder Entwickler selbst ein, so wie sie im **DATEV Developer Portal**
> für seine App-Registrierung hinterlegt sind. Keine echten Secrets committen.

## Sprachen

| Sprache | Ordner | Einstieg |
|---------|--------|----------|
| Python | [python/](python/README.md) | `pip install -e ".[dev]"` |
| C# / .NET | [csharp/](csharp/README.md) | `dotnet test` |
| Java 17+ | [java/](java/README.md) | `mvn test` |
| TypeScript / JavaScript | [typescript/](typescript/README.md) | `npm test` |
| C++17 (+ C-API) | [cpp/](cpp/README.md) | CMake + WinHTTP (Windows) / libcurl |

Damit sind die gängigen Stacks abgedeckt: Backend (Python, Java, C#), Web
(TypeScript) und native Apps (C++ bzw. C über `datev_c.h`).

## Enthaltene Datenservices

| Service | Offizieller Name | Kern-APIs |
|---------|------------------|-----------|
| [buchungsdatenservice](services/buchungsdatenservice/README.md) | Buchungsdatenservice | accounting:extf-files, clients |
| [belegbilderservice](services/belegbilderservice/README.md) | Belegbilderservice | accounting:documents, clients |
| [rechnungsdatenservice](services/rechnungsdatenservice/README.md) | Rechnungsdatenservice 1.0 | accounting:dxso-jobs, clients |
| [accounting-data-exchange](services/accounting-data-exchange/README.md) | Accounting Data Exchange | accounting:data-exchange, clients |

Jeder Ordner unter `services/` enthält **README.md** (Deutsch) und **README.en.md** (English).

## Schnellstart

1. OAuth-App im DATEV Developer Portal registrieren (Sandbox empfohlen).
2. Dort eine **feste, statische Redirect-URI** hinterlegen (darf nicht zur Laufzeit
   zusammengesetzt oder geändert werden, exakt dieselbe URI muss im SDK-Config stehen).
3. `.env.example` nach `.env` kopieren und **Platzhalter** durch Ihre Werte ersetzen.
4. Sprache wählen (Tabelle oben) und das jeweilige README lesen.
5. Sample: Connect → Clients listen → Disconnect (inkl. `POST /revoke`).

English overview: [README.en.md](README.en.md)

## Konfiguration (pro Entwickler / Umgebung)

| Variable | Bedeutung |
|----------|-----------|
| `DATEV_CLIENT_ID` | Client-ID aus dem Developer Portal |
| `DATEV_CLIENT_SECRET` | Client-Secret aus dem Developer Portal |
| `DATEV_REDIRECT_URI` | **Statische** Redirect-URI, identisch zur Portal-Registrierung |
| `DATEV_ENVIRONMENT` | `sandbox` oder `production` |

**Datenbestand** (`<Beraternummer>-<Mandantennummer>`): gehört dem jeweiligen
Kunden und ist hier **nicht** bekannt. Ihre Fachanwendung ermittelt ihn z. B. über
`GET …/clients` nach dem Verbinden oder über eine eigene Einstellung und übergibt
ihn erst dann an das SDK (z. B. für Langzeit-Token mit `datev:iam:client:…`).

## Architektur

```
Ihre App ──► OAuthPkceClient ──► Discovery / Token / Revoke / UserInfo
         └──► ServiceClient ──► DATEV REST (+ redacted HTTP tech log)
                └── TokenStore (InMemory | File)
```

Wichtige Regeln (DATEV Schnittstellenvorgaben Cloud Integration):

- Authorization Code Flow **mit PKCE** (`S256`), frische `state`/`nonce` (≥ 20 Zeichen)
- `enableWindowsSso=true`
- Token-Exchange mit **HTTP Basic** (Client-Credentials)
- **Redirect-URI ist immer statisch** (Config = Portal-Eintrag, nie dynamisch)
- Refresh-Tokens sind **einmalig** — neues RT speichern, altes nicht wiederverwenden
- Disconnect: zuerst `POST /revoke` (`token_type_hint=refresh_token`), dann lokal löschen
- Langzeit-Token erst, wenn der Bestand bekannt ist: `offline_access` +
  `datev:iam:client:<Bestand>`; danach Rechtecheck `GET …/clients/{client-id}`
- Status-Ampel: verbunden / läuft bald ab (&lt; 24 h) / getrennt
- Technischer Log: **kein** Authorization-Header, keine Tokens/Secrets
- Verbundene Anwendungen: https://apps.datev.de/tokrevui

## Ordnerstruktur

- `python/` — Paket `datev_sdk`
- `csharp/` — Lösung `Datev.Sdk`
- `java/` — Maven `de.datev.sdk:datev-sdk`
- `typescript/` — npm-Paket `datev-sdk`
- `cpp/` — CMake-Bibliothek + C-Header
- `docs/` — OAuth- und HTTP-Log-Dokumentation (DE/EN)
- `services/` — Fach-Readmes pro Datenservice

## Lizenz

MIT — siehe [LICENSE](LICENSE).

DATEV® ist eine Marke der DATEV eG. Dieses SDK ist **keine offizielle DATEV Software**.
