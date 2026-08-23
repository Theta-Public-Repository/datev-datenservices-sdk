import { DATEV_SERVICES, PLATFORM_HOSTS } from '../catalog.js';
import { DatevHttpClient, type HttpLogHook } from '../http/client.js';
import type { DatevServiceKey, TokenRecord } from '../models.js';
import type { ServiceDescriptor } from '../catalog.js';

export abstract class DatevServiceBase {
  abstract readonly serviceKey: DatevServiceKey;
  readonly record: TokenRecord;
  readonly oauthClientId: string;
  readonly http: DatevHttpClient;

  constructor(
    record: TokenRecord,
    oauthClientId: string,
    options?: { logHook?: HttpLogHook | null; fetch?: typeof fetch },
  ) {
    if (!record.accessToken) {
      throw new Error('access_token required');
    }
    this.record = record;
    this.oauthClientId = oauthClientId;
    this.http = new DatevHttpClient({
      oauthClientId,
      accessToken: record.accessToken,
      logHook: options?.logHook,
      fetch: options?.fetch,
    });
  }

  get desc(): ServiceDescriptor {
    return DATEV_SERVICES[this.serviceKey];
  }

  protected host(kind: string): string {
    const map = PLATFORM_HOSTS[this.record.environment];
    const url = map[kind];
    if (!url) throw new Error(`unknown platform host kind: ${kind}`);
    return url;
  }

  async listClients(): Promise<unknown[]> {
    const url = `${this.host('clients')}/clients`;
    const resp = await this.http.request('GET', url);
    if (resp.status >= 400) {
      throw new Error(`list clients failed: HTTP ${resp.status} ${resp.text}`);
    }
    const data = resp.json();
    if (Array.isArray(data)) return data;
    if (data && typeof data === 'object' && 'items' in data) {
      return Array.isArray((data as { items: unknown }).items)
        ? (data as { items: unknown[] }).items
        : [];
    }
    return data ? [data] : [];
  }

  async getClient(clientId: string): Promise<unknown> {
    const url = `${this.host('clients')}/clients/${clientId}`;
    const resp = await this.http.request('GET', url, { logResponseBody: true });
    if (resp.status >= 400) {
      throw new Error(`get client failed: HTTP ${resp.status} ${resp.text}`);
    }
    return resp.json();
  }
}
