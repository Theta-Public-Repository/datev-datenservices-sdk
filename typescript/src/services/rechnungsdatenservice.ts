import type { DatevServiceKey } from '../models.js';
import { DatevServiceBase } from './base.js';

/** Rechnungsdatenservice 1.0 — DXSO jobs + clients. */
export class RechnungsdatenserviceClient extends DatevServiceBase {
  readonly serviceKey: DatevServiceKey = 'rechnungsdatenservice';

  async createDxsoJob(
    clientId: string,
    payload: Record<string, unknown>,
  ): Promise<unknown> {
    const url = `${this.host('dxso')}/clients/${clientId}/dxso-jobs`;
    const resp = await this.http.request('POST', url, {
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(payload),
    });
    if (![200, 201, 202].includes(resp.status)) {
      throw new Error(`DXSO create failed: HTTP ${resp.status} ${resp.text}`);
    }
    return resp.text ? resp.json() : { status: resp.status };
  }

  async getDxsoJob(clientId: string, jobId: string): Promise<unknown> {
    const url = `${this.host('dxso')}/clients/${clientId}/dxso-jobs/${jobId}`;
    const resp = await this.http.request('GET', url, { logResponseBody: true });
    if (resp.status >= 400) {
      throw new Error(`DXSO status failed: HTTP ${resp.status} ${resp.text}`);
    }
    return resp.json();
  }
}
