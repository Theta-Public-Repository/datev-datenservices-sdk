/** Environment for DATEV login / API hosts. */
export type Environment = 'production' | 'sandbox';

/** Short-lived access vs long-lived refresh (needs Bestand). */
export type TokenKind = 'short' | 'long';

/** Ampel status for a connected data service. */
export type ConnectionStatus = 'connected' | 'expiring' | 'disconnected';

export type DatevServiceKey =
  | 'buchungsdatenservice'
  | 'belegbilderservice'
  | 'rechnungsdatenservice'
  | 'accounting-data-exchange';

/** Persisted connection / token state for one data service. */
export interface TokenRecord {
  serviceKey: DatevServiceKey;
  environment: Environment;
  tokenKind: TokenKind;
  accessToken?: string | null;
  refreshToken?: string | null;
  accessExpiresAt?: Date | null;
  refreshExpiresAt?: Date | null;
  scopes: string[];
  issuedByName?: string | null;
  issuedByEmail?: string | null;
  /** e.g. 12345-67890 for long refresh tokens */
  bestand?: string | null;
  accessConfirmedAt?: Date | null;
  status: ConnectionStatus;
}

/**
 * OAuth client settings from the DATEV Developer Portal.
 *
 * `redirectUri` MUST be a static absolute URI identical to the portal
 * registration. Never construct it dynamically at runtime.
 */
export interface OAuthClientConfig {
  clientId: string;
  clientSecret: string;
  redirectUri: string;
  environment?: Environment;
}

/** Transient PKCE state between authorize and callback. */
export interface AuthorizeSession {
  serviceKey: DatevServiceKey;
  codeVerifier: string;
  state: string;
  nonce: string;
  scopes: string[];
  tokenKind: TokenKind;
  bestand?: string | null;
}

/** Reject empty, relative, or obviously dynamic redirect URIs. */
export function validateStaticRedirectUri(uri: string): void {
  const u = (uri ?? '').trim();
  if (!u) {
    throw new Error('redirect_uri is required and must be static');
  }
  const ok =
    u.startsWith('https://') ||
    u.startsWith('http://localhost') ||
    u.startsWith('http://127.0.0.1');
  if (!ok) {
    throw new Error(
      'redirect_uri must be an absolute http(s) URI; ' +
        'use exactly the static value registered in the DATEV Developer Portal',
    );
  }
  for (const bad of ['{', '}', '<', '>', '${', '{{']) {
    if (u.includes(bad)) {
      throw new Error(
        'redirect_uri must be static — do not embed templates or dynamic segments',
      );
    }
  }
}

export function createOAuthClientConfig(config: OAuthClientConfig): Required<
  Pick<OAuthClientConfig, 'clientId' | 'clientSecret' | 'redirectUri'>
> & { environment: Environment } {
  validateStaticRedirectUri(config.redirectUri);
  return {
    clientId: config.clientId,
    clientSecret: config.clientSecret,
    redirectUri: config.redirectUri,
    environment: config.environment ?? 'sandbox',
  };
}

export function createTokenRecord(
  partial: Partial<TokenRecord> & Pick<TokenRecord, 'serviceKey'>,
): TokenRecord {
  return {
    environment: 'sandbox',
    tokenKind: 'short',
    scopes: [],
    status: 'disconnected',
    ...partial,
  };
}
