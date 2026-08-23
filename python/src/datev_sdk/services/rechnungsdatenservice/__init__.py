from __future__ import annotations

from datev_sdk.services._base import DatevServiceBase


class RechnungsdatenserviceClient(DatevServiceBase):
    """Rechnungsdatenservice 1.0 — DXSO jobs + clients."""

    service_key = "rechnungsdatenservice"  # type: ignore[assignment]

    async def create_dxso_job(self, client_id: str, payload: dict) -> dict:
        url = f"{self._host('dxso')}/clients/{client_id}/dxso-jobs"
        resp = await self.http.request("POST", url, json_body=payload)
        if resp.status_code not in (200, 201, 202):
            raise RuntimeError(f"DXSO create failed: HTTP {resp.status_code} {resp.text}")
        return resp.json() if resp.content else {"status": resp.status_code}

    async def get_dxso_job(self, client_id: str, job_id: str) -> dict:
        url = f"{self._host('dxso')}/clients/{client_id}/dxso-jobs/{job_id}"
        resp = await self.http.request("GET", url, log_response_body=True)
        if resp.status_code >= 400:
            raise RuntimeError(f"DXSO status failed: HTTP {resp.status_code} {resp.text}")
        return resp.json()
