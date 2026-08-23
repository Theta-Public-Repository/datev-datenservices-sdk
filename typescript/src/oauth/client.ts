import { DATEV_SERVICES, PLATFORM_HOSTS } from '../catalog.js';
import type {
  AuthorizeSession,
  DatevServiceKey,
  OAuthClientConfig,
  TokenKind,
  TokenRecord,
} from '../models.js';
import { createOAuthClientConfig, createTokenRecord } from '../models.js';
import { deriveStatus } from '../status.js';
import { loadDiscovery, type DiscoveryDocument } from './discovery.js';
import {
  basicAuthHeader,
  codeChallengeS256,
  generateCodeVerifier,
  generateNonce,
  generateState,
} from './pkce.js';
import type { TokenStore } from './token-store.js';

export function buildScopes(
  serviceKey: DatevServiceKey,
  tokenKind: TokenKind,
  bestand?: string | null,
): string[] {
  const desc = DATEV_SERVICES[serviceKey];
  const scopes = ['openid', 'profile', ...desc.fachScopes];
  if (tokenKind === 'long') {
    if (!bestand) {
      throw new Error(
        'bestand required for long-lived tokens — obtain it from GET /clients ' +
          'or your host app settings after the customer is known; it is not a global SDK secret',
      );
    }
    scopes.push('offline_access', `datev:iam:client:${bestand}`);
  }
  const seen = new Set<string>();
  const out: string[] = [];
  for (const s of scopes) {
    if (!seen.has(s)) {
      seen.add(s);
      out.push(s);
    }
  }
  return out;
}

export interface DisconnectResult {
  revoked: boolean;
  deleted: boolean;
  error: string | null;
}

/** DATEV Authorization Code + PKCE + revoke + userinfo (fetch-based). */
export class OAuthPkceClient {
  private readonly config: ReturnType<typeof createOAuthClientConfig>;
  private readonly store: TokenStore;
  private readonly fetchImpl: typeof fetch;
  private discoveryCache: DiscoveryDocument | null = null;
  private readonly sessions = new Map<string, AuthorizeSession>();

  constructor(
    config: OAuthClientConfig,
    store: TokenStore,
    options?: { fetch?: typeof fetch },
  ) {
    this.config = createOAuthClientConfig(config);
    this.store = store;
    this.fetchImpl = options?.fetch ?? fetch;
  }

  async discovery(): Promise<DiscoveryDocument> {
    if (!this.discoveryCache) {
      this.discoveryCache = await loadDiscovery(
        this.config.environment,
        this.fetchImpl,
      );
    }
    return this.discoveryCache;
  }

  /** Inject discovery in tests without network. */
  setDiscoveryForTests(doc: DiscoveryDocument): void {
    this.discoveryCache = doc;
  }

  async startAuthorize(
    serviceKey: DatevServiceKey,
    options?: { tokenKind?: TokenKind; bestand?: string | null },
  ): Promise<{ url: string; session: AuthorizeSession }> {
    const tokenKind = options?.tokenKind ?? 'short';
    const bestand = options?.bestand ?? null;
    const disc = await this.discovery();
    const codeVerifier = generateCodeVerifier();
    const challenge = await codeChallengeS256(codeVerifier);
    const state = generateState();
    const nonce = generateNonce();
    const scopes = buildScopes(serviceKey, tokenKind, bestand);
    const session: AuthorizeSession = {
      serviceKey,
      codeVerifier,
      state,
      nonce,
      scopes,
      tokenKind,
      bestand,
    };
    this.sessions.set(state, session);

    const params = new URLSearchParams({
      client_id: this.config.clientId,
      response_type: 'code',
      redirect_uri: this.config.redirectUri,
      scope: scopes.join(' '),
      state,
      nonce,
      code_challenge: challenge,
      code_challenge_method: 'S256',
      enableWindowsSso: 'true',
    });
    const url = `${disc.authorizationEndpoint}?${params.toString()}`;
    return { url, session };
  }

  async completeCallback(code: string, state: string): Promise<TokenRecord> {
    const session = this.sessions.get(state);
    this.sessions.delete(state);
    if (!session) {
      throw new Error('unknown or expired OAuth state');
    }
    const disc = await this.discovery();

    // Revoke previous RT for this service before storing a new one
    const existing = this.store.get(session.serviceKey);
    if (existing?.refreshToken) {
      try {
        await this.revokeRaw(disc, existing.refreshToken);
      } catch {
        // best-effort
      }
    }

    const body = new URLSearchParams({
      grant_type: 'authorization_code',
      code,
      redirect_uri: this.config.redirectUri,
      code_verifier: session.codeVerifier,
    });
    const resp = await this.fetchImpl(disc.tokenEndpoint, {
      method: 'POST',
      headers: {
        Authorization: basicAuthHeader(
          this.config.clientId,
          this.config.clientSecret,
        ),
        'Content-Type': 'application/x-www-form-urlencoded',
      },
      body,
    });
    const data = (await safeJson(resp)) as Record<string, unknown>;
    if (!resp.ok) {
      throw new Error(`token exchange failed: HTTP ${resp.status} ${JSON.stringify(data)}`);
    }

    const now = new Date();
    const expiresIn = Number(data.expires_in ?? 3600);
    const atExp = new Date(now.getTime() + expiresIn * 1000);
    let rtExp: Date | null = null;
    if (data.refresh_token_expires_in != null) {
      rtExp = new Date(
        now.getTime() + Number(data.refresh_token_expires_in) * 1000,
      );
    }

    const [name, email] = await this.userinfo(
      disc,
      String(data.access_token ?? ''),
    );

    const record = createTokenRecord({
      serviceKey: session.serviceKey,
      environment: this.config.environment,
      tokenKind: session.tokenKind,
      accessToken: (data.access_token as string) ?? null,
      refreshToken: (data.refresh_token as string) ?? null,
      accessExpiresAt: atExp,
      refreshExpiresAt: rtExp,
      scopes: session.scopes,
      issuedByName: name,
      issuedByEmail: email,
      bestand: session.bestand,
      accessConfirmedAt: null,
      status: 'disconnected',
    });
    this.store.save(record);
    return record;
  }

  /**
   * Long-lived: GET clients/{id} must succeed before status=connected.
   */
  async confirmAccessRights(
    serviceKey: DatevServiceKey,
    clientId: string,
    options?: { clientsBaseUrl?: string },
  ): Promise<TokenRecord> {
    const record = this.store.get(serviceKey);
    if (!record?.accessToken) {
      throw new Error('no token');
    }
    const base =
      options?.clientsBaseUrl ??
      PLATFORM_HOSTS[record.environment].clients!;
    const url = `${base.replace(/\/$/, '')}/clients/${clientId}`;
    const resp = await this.fetchImpl(url, {
      headers: {
        Authorization: `Bearer ${record.accessToken}`,
        'X-DATEV-Client-Id': this.config.clientId,
      },
    });
    if (!resp.ok) {
      record.status = 'disconnected';
      record.accessConfirmedAt = null;
      this.store.save(record);
      throw new Error(`rights check failed: HTTP ${resp.status}`);
    }
    record.accessConfirmedAt = new Date();
    record.bestand = clientId;
    record.status = deriveStatus(
      Boolean(record.refreshToken),
      record.refreshExpiresAt,
      true,
    );
    this.store.save(record);
    return record;
  }

  async markShortConnected(serviceKey: DatevServiceKey): Promise<TokenRecord> {
    const record = this.store.get(serviceKey);
    if (!record?.refreshToken) {
      throw new Error('no token');
    }
    record.accessConfirmedAt = new Date();
    record.status = deriveStatus(true, record.refreshExpiresAt, true);
    this.store.save(record);
    return record;
  }

  async refresh(serviceKey: DatevServiceKey): Promise<TokenRecord> {
    const record = this.store.get(serviceKey);
    if (!record?.refreshToken) {
      throw new Error('no refresh token');
    }
    const disc = await this.discovery();
    const body = new URLSearchParams({
      grant_type: 'refresh_token',
      refresh_token: record.refreshToken,
    });
    const resp = await this.fetchImpl(disc.tokenEndpoint, {
      method: 'POST',
      headers: {
        Authorization: basicAuthHeader(
          this.config.clientId,
          this.config.clientSecret,
        ),
        'Content-Type': 'application/x-www-form-urlencoded',
      },
      body,
    });
    const data = (await safeJson(resp)) as Record<string, unknown>;
    if (!resp.ok) {
      throw new Error(`refresh failed: HTTP ${resp.status} ${JSON.stringify(data)}`);
    }
    const now = new Date();
    record.accessToken =
      (data.access_token as string) ?? record.accessToken ?? null;
    // RT single-use: always take rotated refresh_token when present
    if (data.refresh_token) {
      record.refreshToken = data.refresh_token as string;
    }
    if (data.expires_in != null) {
      record.accessExpiresAt = new Date(
        now.getTime() + Number(data.expires_in) * 1000,
      );
    }
    if (data.refresh_token_expires_in != null) {
      record.refreshExpiresAt = new Date(
        now.getTime() + Number(data.refresh_token_expires_in) * 1000,
      );
    }
    record.status = deriveStatus(
      Boolean(record.refreshToken),
      record.refreshExpiresAt,
      record.accessConfirmedAt != null,
    );
    this.store.save(record);
    return record;
  }

  /**
   * Revoke at DATEV first. On revoke failure: still delete locally, return error.
   */
  async disconnect(serviceKey: DatevServiceKey): Promise<DisconnectResult> {
    const record = this.store.get(serviceKey);
    const result: DisconnectResult = {
      revoked: false,
      deleted: false,
      error: null,
    };
    if (!record) {
      result.deleted = true;
      return result;
    }
    const disc = await this.discovery();
    if (record.refreshToken) {
      try {
        await this.revokeRaw(disc, record.refreshToken);
        result.revoked = true;
      } catch (exc) {
        result.error = exc instanceof Error ? exc.message : String(exc);
      }
    }
    this.store.delete(serviceKey);
    result.deleted = true;
    return result;
  }

  /** Exposed for tests that mock revoke ordering. */
  async revokeRaw(disc: DiscoveryDocument, refreshToken: string): Promise<void> {
    const body = new URLSearchParams({
      token: refreshToken,
      token_type_hint: 'refresh_token',
    });
    const resp = await this.fetchImpl(disc.revocationEndpoint, {
      method: 'POST',
      headers: {
        Authorization: basicAuthHeader(
          this.config.clientId,
          this.config.clientSecret,
        ),
        'Content-Type': 'application/x-www-form-urlencoded',
      },
      body,
    });
    if (resp.status >= 300) {
      throw new Error(`revoke failed: HTTP ${resp.status}`);
    }
  }

  private async userinfo(
    disc: DiscoveryDocument,
    accessToken: string,
  ): Promise<[string | null, string | null]> {
    if (!accessToken) return [null, null];
    const resp = await this.fetchImpl(disc.userinfoEndpoint, {
      headers: { Authorization: `Bearer ${accessToken}` },
    });
    if (!resp.ok) return [null, null];
    const data = (await safeJson(resp)) as Record<string, unknown>;
    return [
      (data.name as string) ?? null,
      (data.email as string) ?? null,
    ];
  }
}

async function safeJson(resp: Response): Promise<unknown> {
  const text = await resp.text();
  if (!text) return {};
  try {
    return JSON.parse(text) as unknown;
  } catch {
    return { raw: text };
  }
}
