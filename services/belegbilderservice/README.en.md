# Belegbilderservice

## What is it?

**Belegbilderservice** uploads receipt/document images to DATEV (`accounting:documents`). Keep the official German product name in UIs.

## What does the SDK do?

- OAuth/PKCE like all cloud services
- Client list
- Document upload (synchronous, typically `201`)

**Scopes:** `openid`, `profile`, `datev:accounting:clients`, `datev:accounting:documents`

## Usage (Python)

```python
from datev_sdk.services import BelegbilderserviceClient
client = BelegbilderserviceClient(record, oauth_client_id)
await client.upload_document(client_id, "invoice.pdf", pdf_bytes)
```

## Usage (C#)

```csharp
var client = new BelegbilderserviceClient(record, oauthClientId);
await client.UploadDocumentAsync(clientId, "invoice.pdf", bytes);
```

Tokens: https://apps.datev.de/tokrevui  

German: [README.md](README.md)
