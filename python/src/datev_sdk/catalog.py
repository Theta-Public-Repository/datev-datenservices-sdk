from __future__ import annotations

from dataclasses import dataclass

from datev_sdk.models import DatevServiceKey, Environment


@dataclass(frozen=True)
class ServiceDescriptor:
    key: DatevServiceKey
    display_name: str
    """Official DATEV product name (always keep DATEV casing)."""
    fach_scopes: tuple[str, ...]
    api_base_path: str
    """Relative path under accounting host, e.g. platform/v3 for EXTF."""
    clients_api_version: str = "v1"


# API hosts
ACCOUNTING_HOST = {
    Environment.PRODUCTION: "https://api.datev.de/accounting",
    Environment.SANDBOX: "https://sandbox-api.datev.de/accounting",
}

# Dedicated hosts used by DATEV platform APIs (spec servers)
PLATFORM_HOSTS = {
    Environment.PRODUCTION: {
        "clients": "https://accounting-clients.api.datev.de/platform/v2",
        "documents": "https://accounting-documents.api.datev.de/platform/v2",
        "extf": "https://accounting-extf-files.api.datev.de/platform/v3",
        "dxso": "https://accounting-dxso-jobs.api.datev.de/platform/v2",
        "exchange": "https://accounting-data-exchange.api.datev.de/platform/v1",
    },
    Environment.SANDBOX: {
        "clients": "https://accounting-clients.api.datev.de/platform-sandbox/v2",
        "documents": "https://accounting-documents.api.datev.de/platform-sandbox/v2",
        "extf": "https://accounting-extf-files.api.datev.de/platform-sandbox/v3",
        "dxso": "https://accounting-dxso-jobs.api.datev.de/platform-sandbox/v2",
        "exchange": "https://accounting-data-exchange.api.datev.de/platform-sandbox/v1",
    },
}

ISSUERS = {
    Environment.PRODUCTION: "https://login.datev.de/openid",
    Environment.SANDBOX: "https://login.datev.de/openidsandbox",
}

URL_FALLBACKS = {
    Environment.PRODUCTION: {
        "authorization": "https://login.datev.de/openid/authorize",
        "token": "https://api.datev.de/token",
        "revocation": "https://api.datev.de/revoke",
        "userinfo": "https://api.datev.de/userinfo",
    },
    Environment.SANDBOX: {
        "authorization": "https://login.datev.de/openidsandbox/authorize",
        "token": "https://sandbox-api.datev.de/token",
        "revocation": "https://sandbox-api.datev.de/revoke",
        "userinfo": "https://sandbox-api.datev.de/userinfo",
    },
}

DATEV_SERVICES: dict[DatevServiceKey, ServiceDescriptor] = {
    "buchungsdatenservice": ServiceDescriptor(
        key="buchungsdatenservice",
        display_name="Buchungsdatenservice",
        fach_scopes=(
            "datev:accounting:clients",
            "datev:accounting:extf-files",
        ),
        api_base_path="extf",
    ),
    "belegbilderservice": ServiceDescriptor(
        key="belegbilderservice",
        display_name="Belegbilderservice",
        fach_scopes=(
            "datev:accounting:clients",
            "datev:accounting:documents",
        ),
        api_base_path="documents",
    ),
    "rechnungsdatenservice": ServiceDescriptor(
        key="rechnungsdatenservice",
        display_name="Rechnungsdatenservice 1.0",
        fach_scopes=(
            "datev:accounting:clients",
            "datev:accounting:dxso-jobs",
        ),
        api_base_path="dxso",
    ),
    "accounting-data-exchange": ServiceDescriptor(
        key="accounting-data-exchange",
        display_name="Accounting Data Exchange",
        fach_scopes=(
            "datev:accounting:clients",
            "datev:accounting:exchange",
        ),
        api_base_path="exchange",
    ),
}

TOKREVUI_URL = "https://apps.datev.de/tokrevui"

EXPIRING_THRESHOLD_SECONDS = 24 * 60 * 60
