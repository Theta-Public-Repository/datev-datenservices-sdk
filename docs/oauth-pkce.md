# OAuth / PKCE (Deutsch)

## Flow

1. **Discovery** laden: `{issuer}/.well-known/openid-configuration`  
   - Produktion: `https://login.datev.de/openid`  
   - Sandbox: `https://login.datev.de/openidsandbox`
2. **PKCE**: Code-Verifier (43–128 Zeichen), Challenge = Base64URL(SHA-256(verifier)), `code_challenge_method=S256`.
3. **Authorize**: Browser öffnen mit `client_id`, `response_type=code`, **`redirect_uri` (statisch)**, `scope`, `state` (≥20), `nonce` (≥20), `code_challenge`, `enableWindowsSso=true`.
4. **Callback**: `code` + `state` prüfen → Token-Endpoint mit HTTP Basic + `grant_type=authorization_code` + `code_verifier`.
5. **UserInfo**: Claim `name` als „Autorisiert von“ speichern.
6. Optional **Clients listen** (`GET …/clients`) — erst hier (oder über Einstellungen Ihrer App) kennen Sie den Kunden-Datenbestand.
7. **Langzeit-Token** (optional): erneuter Authorize mit `offline_access` + `datev:iam:client:<Bestand>`, dann Rechtecheck `GET …/clients/{client-id}`.
8. **Refresh**: neues Access- und Refresh-Token speichern (RT single-use).
9. **Disconnect**: `POST /revoke` mit `token=…&token_type_hint=refresh_token` (Basic Auth), danach lokalen Speicher löschen.

## Redirect-URI (hart)

Die Redirect-URI muss **exakt** der im DATEV Developer Portal hinterlegten URI entsprechen.
Sie ist **statisch**: nicht aus Request-Parametern, Mandanten-IDs oder Hostnamen zur Laufzeit zusammensetzen.
Authorize und Token-Exchange verwenden dieselbe Config-URI.

## Scopes

Kurzzeit: `openid` (+ optional `profile`) + fachliche Scopes des Datenservice.  
Langzeit zusätzlich (erst wenn Bestand bekannt): `offline_access`, `datev:iam:client:<Beraternummer>-<Mandantennummer>`.

## Umgebungs-Fallbacks (wenn Discovery ausfällt)

| | Authorization | Token | Revoke |
|---|---|---|---|
| Prod | `login.datev.de/openid/authorize` | `api.datev.de/token` | `api.datev.de/revoke` |
| Sandbox | `login.datev.de/openidsandbox/authorize` | `sandbox-api.datev.de/token` | `sandbox-api.datev.de/revoke` |
