import { ISSUERS, URL_FALLBACKS } from '../catalog.js';
import type { Environment } from '../models.js';

export interface DiscoveryDocument {
  issuer: string;
  authorizationEndpoint: string;
  tokenEndpoint: string;
  revocationEndpoint: string;
  userinfoEndpoint: string;
}

export async function loadDiscovery(
  environment: Environment,
  fetchImpl: typeof fetch = fetch,
): Promise<DiscoveryDocument> {
  const issuer = ISSUERS[environment];
  const fb = URL_FALLBACKS[environment];
  const url = `${issuer}/.well-known/openid-configuration`;
  try {
    const resp = await fetchImpl(url);
    if (!resp.ok) throw new Error(`discovery HTTP ${resp.status}`);
    const data = (await resp.json()) as Record<string, string>;
    return {
      issuer: data.issuer ?? issuer,
      authorizationEndpoint: data.authorization_endpoint ?? fb.authorization,
      tokenEndpoint: data.token_endpoint ?? fb.token,
      revocationEndpoint: data.revocation_endpoint ?? fb.revocation,
      userinfoEndpoint: data.userinfo_endpoint ?? fb.userinfo,
    };
  } catch {
    return {
      issuer,
      authorizationEndpoint: fb.authorization,
      tokenEndpoint: fb.token,
      revocationEndpoint: fb.revocation,
      userinfoEndpoint: fb.userinfo,
    };
  }
}
