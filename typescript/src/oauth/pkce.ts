export const MIN_STATE_NONCE_LENGTH = 20;

function getCrypto(): Crypto {
  const c = globalThis.crypto;
  if (!c?.getRandomValues) {
    throw new Error('Web Crypto (crypto.getRandomValues) is required');
  }
  return c;
}

function base64Url(data: Uint8Array): string {
  let binary = '';
  for (let i = 0; i < data.length; i++) {
    binary += String.fromCharCode(data[i]!);
  }
  const b64 =
    typeof btoa === 'function'
      ? btoa(binary)
      : Buffer.from(data).toString('base64');
  return b64.replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/g, '');
}

function randomBytes(n: number): Uint8Array {
  const buf = new Uint8Array(n);
  getCrypto().getRandomValues(buf);
  return buf;
}

/** PKCE code_verifier: 43..128 chars from the url-safe alphabet. */
export function generateCodeVerifier(length = 64): string {
  if (length < 43 || length > 128) {
    throw new Error('PKCE code_verifier length must be 43..128');
  }
  // Over-generate then trim — same idea as Python secrets.token_urlsafe
  const raw = base64Url(randomBytes(length));
  return raw.slice(0, length);
}

/** S256 code_challenge (async — uses Web Crypto subtle). */
export async function codeChallengeS256(verifier: string): Promise<string> {
  const crypto = getCrypto();
  if (!crypto.subtle) {
    throw new Error('Web Crypto subtle.digest is required for PKCE S256');
  }
  const data = new TextEncoder().encode(verifier);
  const digest = await crypto.subtle.digest('SHA-256', data);
  return base64Url(new Uint8Array(digest));
}

export function generateNonce(): string {
  const nonce = base64Url(randomBytes(24));
  if (nonce.length < MIN_STATE_NONCE_LENGTH) {
    throw new Error('generated nonce shorter than DATEV minimum');
  }
  return nonce;
}

export function generateState(): string {
  const state = base64Url(randomBytes(24));
  if (state.length < MIN_STATE_NONCE_LENGTH) {
    throw new Error('generated state shorter than DATEV minimum');
  }
  return state;
}

export function basicAuthHeader(clientId: string, clientSecret: string): string {
  const raw = `${clientId}:${clientSecret}`;
  const bytes = new TextEncoder().encode(raw);
  let binary = '';
  for (let i = 0; i < bytes.length; i++) {
    binary += String.fromCharCode(bytes[i]!);
  }
  const b64 =
    typeof btoa === 'function'
      ? btoa(binary)
      : Buffer.from(bytes).toString('base64');
  return 'Basic ' + b64;
}

/** Strip Authorization (and keep other headers) for tech logs. */
export function redactHeaders(
  headers: Record<string, string> | Headers | null | undefined,
): Record<string, string> {
  if (!headers) return {};
  const out: Record<string, string> = {};
  if (headers instanceof Headers) {
    headers.forEach((v, k) => {
      out[k] = k.toLowerCase() === 'authorization' ? '[REDACTED]' : v;
    });
    return out;
  }
  for (const [k, v] of Object.entries(headers)) {
    out[k] = k.toLowerCase() === 'authorization' ? '[REDACTED]' : String(v);
  }
  return out;
}

export function looksLikeSecret(value: string): boolean {
  const lower = value.toLowerCase();
  return (
    lower.includes('bearer ') ||
    lower.includes('eyj') ||
    lower.includes('refresh_token') ||
    lower.includes('access_token') ||
    lower.includes('client_secret')
  );
}
