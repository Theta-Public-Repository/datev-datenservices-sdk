import type { DatevServiceKey } from '../models.js';
import { DatevServiceBase } from './base.js';

/** Buchungsdatenservice — EXTF import + job poll + clients. */
export class BuchungsdatenserviceClient extends DatevServiceBase {
  readonly serviceKey: DatevServiceKey = 'buchungsdatenservice';

  async importExtf(
    clientId: string,
    filename: string,
    content: Uint8Array | ArrayBuffer,
    options?: {
      referenceId?: string | null;
      clientApplicationVersion?: string;
    },
  ): Promise<Record<string, unknown>> {
    if (!filename.startsWith('EXTF_') || !filename.endsWith('.csv')) {
      throw new Error('filename must match EXTF_*.csv');
    }
    const bytes =
      content instanceof Uint8Array ? content : new Uint8Array(content);
    if (bytes.byteLength > 50 * 1024 * 1024) {
      throw new Error('file exceeds 50 MB');
    }
    const url = `${this.host('extf')}/clients/${clientId}/extf-files/import`;
    const headers: Record<string, string> = {
      'Content-Type': 'application/octet-stream',
      Filename: filename,
      'Client-Application-Version':
        options?.clientApplicationVersion ?? 'datev-sdk/0.1',
    };
    if (options?.referenceId) {
      headers['Reference-Id'] = options.referenceId;
    }
    const resp = await this.http.request('POST', url, {
      headers,
      body: bytes as unknown as BodyInit,
    });
    if (resp.status !== 202 && resp.status !== 200) {
      throw new Error(`EXTF import failed: HTTP ${resp.status} ${resp.text}`);
    }
    return {
      status: resp.status,
      location:
        resp.headers.get('Location') ?? resp.headers.get('location') ?? null,
      retry_after:
        resp.headers.get('Retry-After') ??
        resp.headers.get('retry-after') ??
        null,
      transaction_id: resp.headers.get('X-Global-Transaction-ID'),
    };
  }

  async getExtfJob(clientId: string, jobId: string): Promise<unknown> {
    const url = `${this.host('extf')}/clients/${clientId}/extf-files/jobs/${jobId}`;
    const resp = await this.http.request('GET', url, { logResponseBody: true });
    if (resp.status >= 400) {
      throw new Error(`EXTF job status failed: HTTP ${resp.status} ${resp.text}`);
    }
    return resp.json();
  }
}
