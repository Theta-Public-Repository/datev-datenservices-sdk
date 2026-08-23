import type { DatevServiceKey, TokenRecord } from '../models.js';

export interface TokenStore {
  get(serviceKey: DatevServiceKey): TokenRecord | null;
  save(record: TokenRecord): void;
  delete(serviceKey: DatevServiceKey): void;
}

export class InMemoryTokenStore implements TokenStore {
  private readonly data = new Map<string, TokenRecord>();

  get(serviceKey: DatevServiceKey): TokenRecord | null {
    return this.data.get(serviceKey) ?? null;
  }

  save(record: TokenRecord): void {
    this.data.set(record.serviceKey, record);
  }

  delete(serviceKey: DatevServiceKey): void {
    this.data.delete(serviceKey);
  }
}
