# Rechnungsdatenservice 1.0

## Was ist das?

Der **Rechnungsdatenservice 1.0** steuert DXSO-Jobs (Belege online / Kassenbuch online u. a.). Den Zusatz „1.0“ im Anzeigenamen beibehalten.

## Was macht das SDK?

- OAuth/PKCE
- Mandantenliste
- DXSO-Job anlegen und Status abfragen (Polling nur bei Nutzeraktion/Schedule — kein 24/7-Dauerpolling)

**Scopes:** `openid`, `profile`, `datev:accounting:clients`, `datev:accounting:dxso-jobs`  
Langzeit: Bestand erst nach `list_clients()` / App-Einstellung an das SDK übergeben. Redirect-URI **statisch** (Developer Portal).

## Nutzung (Python)

```python
from datev_sdk.services import RechnungsdatenserviceClient
client = RechnungsdatenserviceClient(record, oauth_client_id)
await client.create_dxso_job(client_id, {"...": "..."})
await client.get_dxso_job(client_id, job_id)
```

## Nutzung (C#)

```csharp
var client = new RechnungsdatenserviceClient(record, oauthClientId);
await client.CreateDxsoJobAsync(clientId, json);
await client.GetDxsoJobAsync(clientId, jobId);
```

Tokens: https://apps.datev.de/tokrevui  

English: [README.en.md](README.en.md)
