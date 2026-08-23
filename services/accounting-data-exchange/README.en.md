# Accounting Data Exchange

## What is it?

**Accounting Data Exchange** exports accounting data (postings, accounts, OPOS, trial balance, etc.) asynchronously via job endpoints.

## What does the SDK do?

- OAuth/PKCE
- Client list
- Start export jobs and poll status

**Scopes:** `openid`, `profile`, `datev:accounting:clients`, `datev:accounting:exchange`  
Long-lived: pass Bestand only after `list_clients()` / your app settings. Redirect URI must be **static** (Developer Portal).

## Usage (Python)

```python
from datev_sdk.services import AccountingDataExchangeClient
client = AccountingDataExchangeClient(record, oauth_client_id)
await client.start_export(client_id, {"...": "..."})
await client.get_job(client_id, job_id)
```

## Usage (C#)

```csharp
var client = new AccountingDataExchangeClient(record, oauthClientId);
await client.StartExportAsync(clientId, json);
await client.GetJobAsync(clientId, jobId);
```

Tokens: https://apps.datev.de/tokrevui  

German: [README.md](README.md)
