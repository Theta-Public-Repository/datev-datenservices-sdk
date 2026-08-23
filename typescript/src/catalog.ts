import type { DatevServiceKey, Environment } from './models.js';

export interface ServiceDescriptor {
  key: DatevServiceKey;
  /** Official DATEV product name (keep DATEV casing). */
  displayName: string;
  fachScopes: readonly string[];
  /** Key into PLATFORM_HOSTS, e.g. extf / documents / dxso / exchange. */
  apiBasePath: string;
  clientsApiVersion?: string;
}

export const ACCOUNTING_HOST: Record<Environment, string> = {
  production: 'https://api.datev.de/accounting',
  sandbox: 'https://sandbox-api.datev.de/accounting',
};

/** Dedicated hosts used by DATEV platform APIs (spec servers). */
export const PLATFORM_HOSTS: Record<Environment, Record<string, string>> = {
  production: {
    clients: 'https://accounting-clients.api.datev.de/platform/v2',
    documents: 'https://accounting-documents.api.datev.de/platform/v2',
    extf: 'https://accounting-extf-files.api.datev.de/platform/v3',
    dxso: 'https://accounting-dxso-jobs.api.datev.de/platform/v2',
    exchange: 'https://accounting-data-exchange.api.datev.de/platform/v1',
  },
  sandbox: {
    clients: 'https://accounting-clients.api.datev.de/platform-sandbox/v2',
    documents: 'https://accounting-documents.api.datev.de/platform-sandbox/v2',
    extf: 'https://accounting-extf-files.api.datev.de/platform-sandbox/v3',
    dxso: 'https://accounting-dxso-jobs.api.datev.de/platform-sandbox/v2',
    exchange: 'https://accounting-data-exchange.api.datev.de/platform-sandbox/v1',
  },
};

export const ISSUERS: Record<Environment, string> = {
  production: 'https://login.datev.de/openid',
  sandbox: 'https://login.datev.de/openidsandbox',
};

export const URL_FALLBACKS: Record<
  Environment,
  {
    authorization: string;
    token: string;
    revocation: string;
    userinfo: string;
  }
> = {
  production: {
    authorization: 'https://login.datev.de/openid/authorize',
    token: 'https://api.datev.de/token',
    revocation: 'https://api.datev.de/revoke',
    userinfo: 'https://api.datev.de/userinfo',
  },
  sandbox: {
    authorization: 'https://login.datev.de/openidsandbox/authorize',
    token: 'https://sandbox-api.datev.de/token',
    revocation: 'https://sandbox-api.datev.de/revoke',
    userinfo: 'https://sandbox-api.datev.de/userinfo',
  },
};

export const DATEV_SERVICES: Record<DatevServiceKey, ServiceDescriptor> = {
  buchungsdatenservice: {
    key: 'buchungsdatenservice',
    displayName: 'Buchungsdatenservice',
    fachScopes: ['datev:accounting:clients', 'datev:accounting:extf-files'],
    apiBasePath: 'extf',
  },
  belegbilderservice: {
    key: 'belegbilderservice',
    displayName: 'Belegbilderservice',
    fachScopes: ['datev:accounting:clients', 'datev:accounting:documents'],
    apiBasePath: 'documents',
  },
  rechnungsdatenservice: {
    key: 'rechnungsdatenservice',
    displayName: 'Rechnungsdatenservice 1.0',
    fachScopes: ['datev:accounting:clients', 'datev:accounting:dxso-jobs'],
    apiBasePath: 'dxso',
  },
  'accounting-data-exchange': {
    key: 'accounting-data-exchange',
    displayName: 'Accounting Data Exchange',
    fachScopes: ['datev:accounting:clients', 'datev:accounting:exchange'],
    apiBasePath: 'exchange',
  },
};

export const TOKREVUI_URL = 'https://apps.datev.de/tokrevui';

/** Status flips to expiring when refresh remaining &lt; 24 h. */
export const EXPIRING_THRESHOLD_SECONDS = 24 * 60 * 60;
