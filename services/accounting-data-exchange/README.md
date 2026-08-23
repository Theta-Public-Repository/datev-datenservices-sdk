# Accounting Data Exchange

## Was ist das?

**Accounting Data Exchange** exportiert Rechnungswesen-Daten (Buchungen, Konten, OPOS, SuSa u. a.) asynchron über Job-Endpunkte.

## Was macht das SDK?

- OAuth/PKCE
- Mandantenliste
- Export-Job starten und Status abfragen

**Scopes:** `openid`, `profile`, `datev:accounting:clients`, `datev:accounting:exchange`  
Langzeit: Bestand erst nach `list_clients()` / App-Einstellung an das SDK übergeben. Redirect-URI **statisch** (Developer Portal).

## Nutzung (Python)

```python
from datev_sdk.services import AccountingDataExchangeClient
client = AccountingDataExchangeClient(record, oauth_client_id)
await client.start_export(client_id, {"...": "..."})
await client.get_job(client_id, job_id)
```

## Nutzung (C#)

```csharp
var client = new AccountingDataExchangeClient(record, oauthClientId);
await client.StartExportAsync(clientId, json);
await client.GetJobAsync(clientId, jobId);
```

Tokens: https://apps.datev.de/tokrevui  

English: [README.en.md](README.en.md)
