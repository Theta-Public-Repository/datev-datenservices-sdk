from __future__ import annotations

from datev_sdk.services._base import DatevServiceBase


class AccountingDataExchangeClient(DatevServiceBase):
    """Accounting Data Exchange — export jobs + clients."""

    service_key = "accounting-data-exchange"  # type: ignore[assignment]

    async def start_export(self, client_id: str, payload: dict) -> dict:
        url = f"{self._host('exchange')}/clients/{client_id}/jobs"
        resp = await self.http.request("POST", url, json_body=payload)
        if resp.status_code not in (200, 201, 202):
            raise RuntimeError(f"data-exchange start failed: HTTP {resp.status_code} {resp.text}")
        return resp.json() if resp.content else {"status": resp.status_code}

    async def get_job(self, client_id: str, job_id: str) -> dict:
        url = f"{self._host('exchange')}/clients/{client_id}/jobs/{job_id}"
        resp = await self.http.request("GET", url, log_response_body=True)
        if resp.status_code >= 400:
            raise RuntimeError(f"data-exchange status failed: HTTP {resp.status_code} {resp.text}")
        return resp.json()
