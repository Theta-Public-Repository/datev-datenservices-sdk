# OAuth / PKCE (English)

## Flow

1. Load **discovery**: `{issuer}/.well-known/openid-configuration`  
   - Production: `https://login.datev.de/openid`  
   - Sandbox: `https://login.datev.de/openidsandbox`
2. **PKCE**: code verifier (43–128 chars), challenge = Base64URL(SHA-256(verifier)), `code_challenge_method=S256`.
3. **Authorize**: open browser with `client_id`, `response_type=code`, `redirect_uri`, `scope`, `state` (≥20), `nonce` (≥20), `code_challenge`, `enableWindowsSso=true`.
4. **Callback**: validate `code` + `state` → token endpoint with HTTP Basic + `grant_type=authorization_code` + `code_verifier`.
5. **UserInfo**: persist claim `name` as “authorised by”.
6. **Long-lived**: after token exchange run `GET /clients/{client-id}` — mark connected only on success.
7. **Refresh**: persist rotated access and refresh tokens (RT is single-use).
8. **Disconnect**: `POST /revoke` with `token=…&token_type_hint=refresh_token` (Basic Auth), then clear local store.

## Scopes

Short-lived: `openid` (+ optional `profile`) + service scopes.  
Long-lived also: `offline_access`, `datev:iam:client:<consultant>-<client>`.
