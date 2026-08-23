# Belegbilderservice

## Was ist das?

Der **Belegbilderservice** überträgt Belegbilder/Dokumente an DATEV (accounting:documents). Offizieller Produktname unverändert verwenden.

## Was macht das SDK?

- OAuth/PKCE wie bei allen Cloud-Services
- Mandantenliste
- Dokument-Upload (synchron, typischerweise `201`)

**Scopes:** `openid`, `profile`, `datev:accounting:clients`, `datev:accounting:documents`  
Langzeit: Bestand erst nach `list_clients()` / App-Einstellung an das SDK übergeben. Redirect-URI **statisch** (Developer Portal).

## Nutzung (Python)

```python
from datev_sdk.services import BelegbilderserviceClient
client = BelegbilderserviceClient(record, oauth_client_id)
await client.upload_document(client_id, "rechnung.pdf", pdf_bytes)
```

## Nutzung (C#)

```csharp
var client = new BelegbilderserviceClient(record, oauthClientId);
await client.UploadDocumentAsync(clientId, "rechnung.pdf", bytes);
```

Tokens: https://apps.datev.de/tokrevui  

English: [README.en.md](README.en.md)
