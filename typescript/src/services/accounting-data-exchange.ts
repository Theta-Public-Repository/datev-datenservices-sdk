import type { DatevServiceKey } from '../models.js';
import { DatevServiceBase } from './base.js';

/** Accounting Data Exchange — export jobs + clients. */
export class AccountingDataExchangeClient extends DatevServiceBase {
  readonly serviceKey: DatevServiceKey = 'accounting-data-exchange';

  async startExport(
    clientId: string,
    payload: Record<string, unknown>,
  ): Promise<unknown> {
    const url = `${this.host('exchange')}/clients/${clientId}/jobs`;
    const resp = await this.http.request('POST', url, {
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(payload),
    });
    if (![200, 201, 202].includes(resp.status)) {
      throw new Error(
        `data-exchange start failed: HTTP ${resp.status} ${resp.text}`,
      );
    }
    return resp.text ? resp.json() : { status: resp.status };
  }

  async getJob(clientId: string, jobId: string): Promise<unknown> {
    const url = `${this.host('exchange')}/clients/${clientId}/jobs/${jobId}`;
    const resp = await this.http.request('GET', url, { logResponseBody: true });
    if (resp.status >= 400) {
      throw new Error(
        `data-exchange status failed: HTTP ${resp.status} ${resp.text}`,
      );
    }
    return resp.json();
  }
}
