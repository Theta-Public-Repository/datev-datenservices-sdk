# OAuth / PKCE (English)

## Flow

1. Load **discovery**: `{issuer}/.well-known/openid-configuration`  
   - Production: `https://login.datev.de/openid`  
   - Sandbox: `https://login.datev.de/openidsandbox`
2. **PKCE**: code verifier (43–128 chars), challenge = Base64URL(SHA-256(verifier)), `code_challenge_method=S256`.
3. **Authorize**: open browser with `client_id`, `response_type=code`, **`redirect_uri` (static)**, `scope`, `state` (≥20), `nonce` (≥20), `code_challenge`, `enableWindowsSso=true`.
4. **Callback**: validate `code` + `state` → token endpoint with HTTP Basic + `grant_type=authorization_code` + `code_verifier`.
5. **UserInfo**: persist claim `name` as “authorised by”.
6. Optionally **list clients** (`GET …/clients`) — only then (or via your app’s settings) do you know the customer’s Datenbestand.
7. **Long-lived token** (optional): authorize again with `offline_access` + `datev:iam:client:<Bestand>`, then rights check `GET …/clients/{client-id}`.
8. **Refresh**: persist rotated access and refresh tokens (RT is single-use).
9. **Disconnect**: `POST /revoke` with `token=…&token_type_hint=refresh_token` (Basic Auth), then clear local store.

## Redirect URI (hard rule)

The redirect URI must **exactly** match the URI registered in the DATEV Developer Portal.
It is **static**: do not assemble it at runtime from request parameters, tenant ids, or hostnames.
Authorize and token exchange must use the same configured URI.

## Scopes

Short-lived: `openid` (+ optional `profile`) + service scopes.  
Long-lived (only once Bestand is known): also `offline_access`, `datev:iam:client:<consultant>-<client>`.
