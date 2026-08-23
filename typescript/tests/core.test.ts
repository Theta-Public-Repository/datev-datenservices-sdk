import { describe, expect, it } from 'vitest';

import {
  codeChallengeS256,
  createOAuthClientConfig,
  createTokenRecord,
  deriveStatus,
  formatBerlin,
  generateCodeVerifier,
  generateNonce,
  generateState,
  humanizeRemaining,
  InMemoryTokenStore,
  OAuthPkceClient,
  redactHeaders,
  validateStaticRedirectUri,
} from '../src/index.js';

describe('pkce', () => {
  it('lengths meet DATEV minimum', async () => {
    const v = generateCodeVerifier(64);
    expect(v.length).toBeGreaterThanOrEqual(43);
    expect(v.length).toBeLessThanOrEqual(128);
    const c = await codeChallengeS256(v);
    expect(c.length).toBeGreaterThanOrEqual(40);
    expect(generateState().length).toBeGreaterThanOrEqual(20);
    expect(generateNonce().length).toBeGreaterThanOrEqual(20);
  });
});

describe('redact', () => {
  it('removes Authorization', () => {
    const h = redactHeaders({
      Authorization: 'Bearer secret-token',
      'X-DATEV-Client-Id': 'abc',
    });
    expect(h.Authorization).toBe('[REDACTED]');
    expect(h['X-DATEV-Client-Id']).toBe('abc');
  });
});

describe('status', () => {
  it('deriveStatus boundaries', () => {
    const now = new Date('2026-07-29T12:00:00.000Z');
    expect(deriveStatus(false, null, true, now)).toBe('disconnected');
    expect(deriveStatus(true, null, false, now)).toBe('disconnected');
    const far = new Date(now.getTime() + 10 * 24 * 3600 * 1000);
    expect(deriveStatus(true, far, true, now)).toBe('connected');
    const soon = new Date(now.getTime() + 6 * 3600 * 1000);
    expect(deriveStatus(true, soon, true, now)).toBe('expiring');
    const past = new Date(now.getTime() - 60 * 1000);
    expect(deriveStatus(true, past, true, now)).toBe('disconnected');
  });

  it('formatBerlin exact', () => {
    // 2026-03-14 08:42 UTC = 09:42 Europe/Berlin (CET, before DST 29 Mar 2026)
    const dt = new Date('2026-03-14T08:42:00.000Z');
    expect(formatBerlin(dt)).toBe('14.03.2026 09:42');
  });

  it('humanize remaining', () => {
    const now = new Date('2026-01-01T00:00:00.000Z');
    const later = new Date(now.getTime() + (6 * 3600 + 12 * 60) * 1000);
    expect(humanizeRemaining(later, now)).toContain('6 h');
  });
});

describe('redirect uri', () => {
  it('must be static', () => {
    validateStaticRedirectUri('http://localhost:8765/callback');
    createOAuthClientConfig({
      clientId: 'id',
      clientSecret: 's',
      redirectUri: 'http://localhost:8765/callback',
    });
    expect(() =>
      validateStaticRedirectUri('https://app.example/{tenant}/cb'),
    ).toThrow(/static/);
    expect(() =>
      createOAuthClientConfig({
        clientId: 'id',
        clientSecret: 's',
        redirectUri: 'https://app.example/{tenant}/cb',
      }),
    ).toThrow(/static/);
  });
});

describe('disconnect', () => {
  it('deletes even without token', async () => {
    const store = new InMemoryTokenStore();
    const oauth = new OAuthPkceClient(
      {
        clientId: 'id',
        clientSecret: 'secret',
        redirectUri: 'http://localhost/callback',
      },
      store,
    );
    const result = await oauth.disconnect('buchungsdatenservice');
    expect(result.deleted).toBe(true);
  });

  it('revokes then deletes', async () => {
    const store = new InMemoryTokenStore();
    store.save(
      createTokenRecord({
        serviceKey: 'buchungsdatenservice',
        refreshToken: 'rt-secret',
        accessToken: 'at',
      }),
    );
    const oauth = new OAuthPkceClient(
      {
        clientId: 'id',
        clientSecret: 'secret',
        redirectUri: 'http://localhost/cb',
      },
      store,
    );
    oauth.setDiscoveryForTests({
      issuer: 'https://example',
      authorizationEndpoint: 'https://example/a',
      tokenEndpoint: 'https://example/t',
      revocationEndpoint: 'https://example/r',
      userinfoEndpoint: 'https://example/u',
    });

    const order: string[] = [];
    oauth.revokeRaw = async () => {
      order.push('revoke');
    };
    const originalDelete = store.delete.bind(store);
    store.delete = (key) => {
      order.push('delete');
      originalDelete(key);
    };

    const result = await oauth.disconnect('buchungsdatenservice');
    expect(result.revoked).toBe(true);
    expect(result.deleted).toBe(true);
    expect(order).toEqual(['revoke', 'delete']);
  });

  it('deletes even if revoke fails', async () => {
    const store = new InMemoryTokenStore();
    store.save(
      createTokenRecord({
        serviceKey: 'buchungsdatenservice',
        refreshToken: 'rt-secret',
        accessToken: 'at',
      }),
    );
    const oauth = new OAuthPkceClient(
      {
        clientId: 'id',
        clientSecret: 's',
        redirectUri: 'http://localhost/cb',
      },
      store,
    );
    oauth.setDiscoveryForTests({
      issuer: 'i',
      authorizationEndpoint: 'a',
      tokenEndpoint: 't',
      revocationEndpoint: 'r',
      userinfoEndpoint: 'u',
    });
    oauth.revokeRaw = async () => {
      throw new Error('revoke failed: HTTP 500');
    };

    const result = await oauth.disconnect('buchungsdatenservice');
    expect(result.revoked).toBe(false);
    expect(result.deleted).toBe(true);
    expect(result.error).toBeTruthy();
    expect(store.get('buchungsdatenservice')).toBeNull();
  });
});
