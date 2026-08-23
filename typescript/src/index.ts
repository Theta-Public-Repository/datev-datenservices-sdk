/** DATEV Cloud Data Services SDK for TypeScript. */

export const VERSION = '0.1.0';

export {
  ACCOUNTING_HOST,
  DATEV_SERVICES,
  EXPIRING_THRESHOLD_SECONDS,
  ISSUERS,
  PLATFORM_HOSTS,
  TOKREVUI_URL,
  URL_FALLBACKS,
  type ServiceDescriptor,
} from './catalog.js';

export {
  createOAuthClientConfig,
  createTokenRecord,
  validateStaticRedirectUri,
  type AuthorizeSession,
  type ConnectionStatus,
  type DatevServiceKey,
  type Environment,
  type OAuthClientConfig,
  type TokenKind,
  type TokenRecord,
} from './models.js';

export {
  deriveStatus,
  formatBerlin,
  humanizeRemaining,
} from './status.js';

export {
  basicAuthHeader,
  buildScopes,
  codeChallengeS256,
  generateCodeVerifier,
  generateNonce,
  generateState,
  InMemoryTokenStore,
  loadDiscovery,
  looksLikeSecret,
  MIN_STATE_NONCE_LENGTH,
  OAuthPkceClient,
  redactHeaders,
  type DisconnectResult,
  type DiscoveryDocument,
  type TokenStore,
} from './oauth/index.js';

export {
  DatevHttpClient,
  type DatevHttpResponse,
  type HttpLogEntry,
  type HttpLogHook,
} from './http/index.js';

export {
  AccountingDataExchangeClient,
  BelegbilderserviceClient,
  BuchungsdatenserviceClient,
  DatevServiceBase,
  RechnungsdatenserviceClient,
} from './services/index.js';
