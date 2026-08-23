import type { DatevServiceKey } from '../models.js';
import { DatevServiceBase } from './base.js';

/** Belegbilderservice — document upload (sync) + clients. */
export class BelegbilderserviceClient extends DatevServiceBase {
  readonly serviceKey: DatevServiceKey = 'belegbilderservice';

  async uploadDocument(
    clientId: string,
    filename: string,
    content: Uint8Array | ArrayBuffer,
    options?: { contentType?: string },
  ): Promise<unknown> {
    const bytes =
      content instanceof Uint8Array ? content : new Uint8Array(content);
    const url = `${this.host('documents')}/clients/${clientId}/documents`;
    const resp = await this.http.request('POST', url, {
      headers: {
        'Content-Type': options?.contentType ?? 'application/pdf',
        Filename: filename,
      },
      body: bytes as unknown as BodyInit,
    });
    if (resp.status !== 200 && resp.status !== 201) {
      throw new Error(
        `document upload failed: HTTP ${resp.status} ${resp.text}`,
      );
    }
    return resp.text ? resp.json() : { status: resp.status };
  }
}
