import { redactHeaders } from '../oauth/pkce.js';

export interface HttpLogEntry {
  timestamp: string;
  direction: 'request' | 'response';
  method?: string | null;
  url?: string | null;
  status?: number | null;
  headers: Record<string, string>;
  bodyPreview?: string | null;
  transactionId?: string | null;
}

export type HttpLogHook = (entry: HttpLogEntry) => void;

function berlinClock(): string {
  return new Intl.DateTimeFormat('en-GB', {
    timeZone: 'Europe/Berlin',
    hour: '2-digit',
    minute: '2-digit',
    second: '2-digit',
    hourCycle: 'h23',
  }).format(new Date());
}

export interface DatevHttpResponse {
  status: number;
  headers: Headers;
  text: string;
  json(): unknown;
}

/** Base HTTP client with redacted tech logging and DATEV headers. */
export class DatevHttpClient {
  constructor(
    private readonly options: {
      oauthClientId: string;
      accessToken: string;
      fetch?: typeof fetch;
      logHook?: HttpLogHook | null;
    },
  ) {}

  private emit(entry: HttpLogEntry): void {
    if (!this.options.logHook) return;
    try {
      this.options.logHook(entry);
    } catch {
      // never break the call path for a log hook
    }
  }

  async request(
    method: string,
    url: string,
    init?: {
      headers?: Record<string, string>;
      body?: BodyInit | null;
      logResponseBody?: boolean;
    },
  ): Promise<DatevHttpResponse> {
    const hdrs: Record<string, string> = {
      Authorization: `Bearer ${this.options.accessToken}`,
      'X-DATEV-Client-Id': this.options.oauthClientId,
      ...(init?.headers ?? {}),
    };

    let bodyPreview: string | null = null;
    if (typeof init?.body === 'string') {
      bodyPreview = init.body.length > 2048 ? null : init.body;
    }

    this.emit({
      timestamp: berlinClock(),
      direction: 'request',
      method,
      url,
      headers: redactHeaders(hdrs),
      bodyPreview,
    });

    const fetchImpl = this.options.fetch ?? fetch;
    const resp = await fetchImpl(url, {
      method,
      headers: hdrs,
      body: init?.body ?? undefined,
    });

    const text = await resp.text();
    const rh: Record<string, string> = {};
    resp.headers.forEach((v, k) => {
      rh[k] = v;
    });
    const tx =
      resp.headers.get('X-Global-Transaction-ID') ??
      resp.headers.get('x-global-transaction-id');

    let responsePreview: string | null = null;
    if (init?.logResponseBody || resp.status >= 400) {
      responsePreview = text ? text.slice(0, 4000) : null;
    }

    this.emit({
      timestamp: berlinClock(),
      direction: 'response',
      method,
      url,
      status: resp.status,
      headers: redactHeaders(rh),
      bodyPreview: responsePreview,
      transactionId: tx,
    });

    return {
      status: resp.status,
      headers: resp.headers,
      text,
      json(): unknown {
        if (!text) return {};
        return JSON.parse(text) as unknown;
      },
    };
  }
}
