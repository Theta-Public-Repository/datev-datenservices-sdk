# Rechnungsdatenservice 1.0

## What is it?

**Rechnungsdatenservice 1.0** drives DXSO jobs (e.g. Belege online / Kassenbuch online). Keep the “1.0” suffix in display names.

## What does the SDK do?

- OAuth/PKCE
- Client list
- Create DXSO jobs and poll status (only on user action/schedule — no 24/7 polling)

**Scopes:** `openid`, `profile`, `datev:accounting:clients`, `datev:accounting:dxso-jobs`  
Long-lived: pass Bestand only after `list_clients()` / your app settings. Redirect URI must be **static** (Developer Portal).

## Usage (Python)

```python
from datev_sdk.services import RechnungsdatenserviceClient
client = RechnungsdatenserviceClient(record, oauth_client_id)
await client.create_dxso_job(client_id, {"...": "..."})
await client.get_dxso_job(client_id, job_id)
```

## Usage (C#)

```csharp
var client = new RechnungsdatenserviceClient(record, oauthClientId);
await client.CreateDxsoJobAsync(clientId, json);
await client.GetDxsoJobAsync(clientId, jobId);
```

Tokens: https://apps.datev.de/tokrevui  

German: [README.md](README.md)
