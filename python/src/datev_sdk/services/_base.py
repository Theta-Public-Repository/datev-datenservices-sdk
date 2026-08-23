from __future__ import annotations

from datev_sdk.catalog import PLATFORM_HOSTS, DATEV_SERVICES
from datev_sdk.http.client import DatevHttpClient, HttpLogHook
from datev_sdk.models import DatevServiceKey, Environment, TokenRecord


class DatevServiceBase:
    service_key: DatevServiceKey

    def __init__(
        self,
        record: TokenRecord,
        oauth_client_id: str,
        *,
        log_hook: HttpLogHook | None = None,
    ) -> None:
        if not record.access_token:
            raise ValueError("access_token required")
        self.record = record
        self.oauth_client_id = oauth_client_id
        self.env = record.environment
        self.http = DatevHttpClient(
            oauth_client_id=oauth_client_id,
            access_token=record.access_token,
            log_hook=log_hook,
        )
        self.desc = DATEV_SERVICES[self.service_key]

    def _host(self, kind: str) -> str:
        return PLATFORM_HOSTS[self.env][kind]

    async def list_clients(self) -> list[dict]:
        url = f"{self._host('clients')}/clients"
        resp = await self.http.request("GET", url, log_response_body=False)
        if resp.status_code >= 400:
            raise RuntimeError(f"list clients failed: HTTP {resp.status_code} {resp.text}")
        data = resp.json()
        if isinstance(data, list):
            return data
        if isinstance(data, dict) and "items" in data:
            return list(data["items"])
        return [data] if data else []

    async def get_client(self, client_id: str) -> dict:
        url = f"{self._host('clients')}/clients/{client_id}"
        resp = await self.http.request("GET", url, log_response_body=True)
        if resp.status_code >= 400:
            raise RuntimeError(f"get client failed: HTTP {resp.status_code} {resp.text}")
        return resp.json()
