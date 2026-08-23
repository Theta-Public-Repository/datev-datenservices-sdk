import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { dirname } from 'node:path';

import type { DatevServiceKey, TokenRecord } from '../models.js';
import { createTokenRecord } from '../models.js';
import type { TokenStore } from './token-store.js';

/**
 * JSON file store for local Node samples — encrypt at rest in production.
 * Node.js only. Prefer {@link InMemoryTokenStore} in browsers.
 */
export class FileTokenStore implements TokenStore {
  constructor(private readonly path: string) {
    mkdirSync(dirname(this.path), { recursive: true });
    if (!existsSync(this.path)) {
      writeFileSync(this.path, '{}', 'utf8');
    }
  }

  private load(): Record<string, Record<string, unknown>> {
    return JSON.parse(readFileSync(this.path, 'utf8') || '{}') as Record<
      string,
      Record<string, unknown>
    >;
  }

  private write(data: Record<string, unknown>): void {
    writeFileSync(this.path, JSON.stringify(data, null, 2), 'utf8');
  }

  get(serviceKey: DatevServiceKey): TokenRecord | null {
    const raw = this.load()[serviceKey];
    return raw ? reviveTokenRecord(raw) : null;
  }

  save(record: TokenRecord): void {
    const data = this.load() as Record<string, unknown>;
    data[record.serviceKey] = serializeTokenRecord(record);
    this.write(data);
  }

  delete(serviceKey: DatevServiceKey): void {
    const data = this.load() as Record<string, unknown>;
    delete data[serviceKey];
    this.write(data);
  }
}

function serializeTokenRecord(record: TokenRecord): Record<string, unknown> {
  return {
    ...record,
    accessExpiresAt: record.accessExpiresAt?.toISOString() ?? null,
    refreshExpiresAt: record.refreshExpiresAt?.toISOString() ?? null,
    accessConfirmedAt: record.accessConfirmedAt?.toISOString() ?? null,
  };
}

function reviveTokenRecord(raw: Record<string, unknown>): TokenRecord {
  const toDate = (v: unknown): Date | null =>
    typeof v === 'string' && v ? new Date(v) : null;
  return createTokenRecord({
    serviceKey: raw.serviceKey as TokenRecord['serviceKey'],
    environment: (raw.environment as TokenRecord['environment']) ?? 'sandbox',
    tokenKind: (raw.tokenKind as TokenRecord['tokenKind']) ?? 'short',
    accessToken: (raw.accessToken as string) ?? null,
    refreshToken: (raw.refreshToken as string) ?? null,
    accessExpiresAt: toDate(raw.accessExpiresAt),
    refreshExpiresAt: toDate(raw.refreshExpiresAt),
    scopes: Array.isArray(raw.scopes) ? (raw.scopes as string[]) : [],
    issuedByName: (raw.issuedByName as string) ?? null,
    issuedByEmail: (raw.issuedByEmail as string) ?? null,
    bestand: (raw.bestand as string) ?? null,
    accessConfirmedAt: toDate(raw.accessConfirmedAt),
    status: (raw.status as TokenRecord['status']) ?? 'disconnected',
  });
}
