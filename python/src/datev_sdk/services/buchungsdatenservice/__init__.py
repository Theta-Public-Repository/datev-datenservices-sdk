from __future__ import annotations

from datev_sdk.services._base import DatevServiceBase


class BuchungsdatenserviceClient(DatevServiceBase):
    """Buchungsdatenservice — EXTF import + job poll + clients."""

    service_key = "buchungsdatenservice"  # type: ignore[assignment]

    async def import_extf(
        self,
        client_id: str,
        filename: str,
        content: bytes,
        *,
        reference_id: str | None = None,
        client_application_version: str = "datev-sdk/0.1",
    ) -> dict:
        if not filename.startswith("EXTF_") or not filename.endswith(".csv"):
            raise ValueError("filename must match EXTF_*.csv")
        if len(content) > 50 * 1024 * 1024:
            raise ValueError("file exceeds 50 MB")
        url = f"{self._host('extf')}/clients/{client_id}/extf-files/import"
        headers = {
            "Content-Type": "application/octet-stream",
            "Filename": filename,
            "Client-Application-Version": client_application_version,
        }
        if reference_id:
            headers["Reference-Id"] = reference_id
        resp = await self.http.request("POST", url, headers=headers, content=content)
        if resp.status_code not in (202, 200):
            raise RuntimeError(f"EXTF import failed: HTTP {resp.status_code} {resp.text}")
        location = resp.headers.get("Location") or resp.headers.get("location")
        return {
            "status": resp.status_code,
            "location": location,
            "retry_after": resp.headers.get("Retry-After") or resp.headers.get("retry-after"),
            "transaction_id": resp.headers.get("X-Global-Transaction-ID"),
        }

    async def get_extf_job(self, client_id: str, job_id: str) -> dict:
        url = f"{self._host('extf')}/clients/{client_id}/extf-files/jobs/{job_id}"
        resp = await self.http.request("GET", url, log_response_body=True)
        if resp.status_code >= 400:
            raise RuntimeError(f"EXTF job status failed: HTTP {resp.status_code} {resp.text}")
        return resp.json()
