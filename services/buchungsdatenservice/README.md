# Buchungsdatenservice

## Was ist das?

Der **Buchungsdatenservice** ist der offizielle DATEV-Cloud-Datenservice für den Import von Buchungsdaten (EXTF/CSV) in das Rechnungswesen. In DATEV-Dokumentation immer mit diesem Namen schreiben.

## Was macht das SDK?

- OAuth 2.0 / OIDC mit PKCE (kurz- oder Langzeit-Refresh-Token)
- Mandantenliste (`accounting:clients`)
- EXTF-Import (`POST …/extf-files/import`) und Job-Status (`GET …/extf-files/jobs/{id}`)
- Disconnect inkl. `POST /revoke`

**Scopes:** `openid`, `profile`, `datev:accounting:clients`, `datev:accounting:extf-files`  
Langzeit zusätzlich: `offline_access`, `datev:iam:client:<Berater>-<Mandant>`

## Nutzung (Python)

```python
from datev_sdk.services import BuchungsdatenserviceClient
# nach erfolgreichem OAuth:
client = BuchungsdatenserviceClient(record, oauth_client_id)
await client.list_clients()
await client.import_extf(client_id, "EXTF_buchungen.csv", raw_bytes)
```

## Nutzung (C#)

```csharp
var client = new BuchungsdatenserviceClient(record, oauthClientId);
await client.ListClientsAsync();
await client.ImportExtfAsync(clientId, "EXTF_buchungen.csv", bytes);
```

## Hinweise

- Dateiname muss dem Muster `EXTF_*.csv` entsprechen; max. 50 MB.
- Tokens verwalten: [Verbundene Anwendungen](https://apps.datev.de/tokrevui)
- Bei API-Fehlern Hilfe-URL aus der DATEV-Antwort anzeigen — niemals „DATEV anrufen“.

English: [README.en.md](README.en.md)
