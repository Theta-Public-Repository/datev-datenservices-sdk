# DATEV Datenservices SDK

Entwicklerbibliotheken (**Python** und **C#**) für die Anbindung der DATEV-Cloud-Datenservices
über OAuth 2.0 / OpenID Connect mit PKCE — abgeleitet aus einer produktionsreifen
Verbindungsstrecke (Authorization Code Flow, Revoke, UserInfo, Rechtecheck, technischer HTTP-Log).

> Keine Evkrino-/Mandanten-UI. Sie bringen eigene OAuth-Client-Credentials mit
> (DATEV App-Registrierung). Keine Secrets in diesem Repository.

## Enthaltene Datenservices

| Service | Offizieller Name | Kern-APIs |
|---------|------------------|-----------|
| [buchungsdatenservice](services/buchungsdatenservice/README.md) | Buchungsdatenservice | accounting:extf-files, clients |
| [belegbilderservice](services/belegbilderservice/README.md) | Belegbilderservice | accounting:documents, clients |
| [rechnungsdatenservice](services/rechnungsdatenservice/README.md) | Rechnungsdatenservice 1.0 | accounting:dxso-jobs, clients |
| [accounting-data-exchange](services/accounting-data-exchange/README.md) | Accounting Data Exchange | accounting:data-exchange, clients |

Jeder Ordner unter `services/` enthält **README.md** (Deutsch) und **README.en.md** (English).

## Schnellstart

1. OAuth-App bei DATEV registrieren (Sandbox empfohlen).
2. `.env.example` nach `.env` kopieren und Client-ID/Secret/Redirect-URI setzen.
3. Python: siehe `python/README.md` — oder C#: siehe `csharp/README.md`.
4. Sample: Connect → Clients listen → Disconnect (inkl. `POST /revoke`).

English overview: [README.en.md](README.en.md)

## Architektur

```
App ──► OAuthPkceClient ──► Discovery / Token / Revoke / UserInfo
  └──► ServiceClient ──► DATEV REST (+ redacted HTTP tech log)
         └── TokenStore (InMemory | File)
```

Gemeinsame Regeln (DATEV Schnittstellenvorgaben Cloud Integration):

- Authorization Code Flow **mit PKCE** (`S256`), frische `state`/`nonce` (≥ 20 Zeichen)
- `enableWindowsSso=true`
- Token-Exchange mit **HTTP Basic** (Client-Credentials)
- Refresh-Tokens sind **einmalig** — neues RT speichern, altes nicht wiederverwenden
- Disconnect: zuerst `POST /revoke` (`token_type_hint=refresh_token`), dann lokal löschen
- Langzeit-Token: `offline_access` + `datev:iam:client:<Berater>-<Mandant>`; Rechtecheck `GET …/clients/{client-id}`
- Status-Ampel: verbunden / läuft bald ab (&lt; 24 h) / getrennt
- Technischer Log: **kein** Authorization-Header, keine Tokens/Secrets
- Verbundene Anwendungen: https://apps.datev.de/tokrevui

## Ordnerstruktur

- `python/` — Paket `datev_sdk`
- `csharp/` — Lösung `Datev.Sdk`
- `docs/` — OAuth- und HTTP-Log-Dokumentation (DE/EN)
- `services/` — Fach-Readmes pro Datenservice

## Lizenz

MIT — siehe [LICENSE](LICENSE).

DATEV® ist eine Marke der DATEV eG. Dieses SDK ist keine offizielle DATEV-Software.
