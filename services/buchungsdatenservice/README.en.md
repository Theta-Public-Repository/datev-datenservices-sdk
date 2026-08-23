# Buchungsdatenservice

## What is it?

**Buchungsdatenservice** is DATEV’s cloud data service for posting/EXTF CSV imports into accounting. Always use this official German product name in UI copy.

## What does the SDK do?

- OAuth 2.0 / OIDC with PKCE (short- or long-lived refresh tokens)
- Client list (`accounting:clients`)
- EXTF import (`POST …/extf-files/import`) and job status (`GET …/extf-files/jobs/{id}`)
- Disconnect including `POST /revoke`

**Scopes:** `openid`, `profile`, `datev:accounting:clients`, `datev:accounting:extf-files`  
Long-lived also: `offline_access`, `datev:iam:client:<consultant>-<client>`

## Usage (Python)

```python
from datev_sdk.services import BuchungsdatenserviceClient
client = BuchungsdatenserviceClient(record, oauth_client_id)
await client.list_clients()
await client.import_extf(client_id, "EXTF_buchungen.csv", raw_bytes)
```

## Usage (C#)

```csharp
var client = new BuchungsdatenserviceClient(record, oauthClientId);
await client.ListClientsAsync();
await client.ImportExtfAsync(clientId, "EXTF_buchungen.csv", bytes);
```

## Notes

- Filename must match `EXTF_*.csv`; max 50 MB.
- Manage tokens: [Connected applications](https://apps.datev.de/tokrevui)
- On API errors, show the help URL from the DATEV response — never tell users to “call DATEV”.

German: [README.md](README.md)
