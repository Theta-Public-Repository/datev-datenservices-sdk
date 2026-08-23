from __future__ import annotations

from datev_sdk.services._base import DatevServiceBase


class BelegbilderserviceClient(DatevServiceBase):
    """Belegbilderservice — document upload (sync) + clients."""

    service_key = "belegbilderservice"  # type: ignore[assignment]

    async def upload_document(
        self,
        client_id: str,
        filename: str,
        content: bytes,
        *,
        content_type: str = "application/pdf",
    ) -> dict:
        url = f"{self._host('documents')}/clients/{client_id}/documents"
        headers = {
            "Content-Type": content_type,
            "Filename": filename,
        }
        resp = await self.http.request("POST", url, headers=headers, content=content)
        if resp.status_code not in (200, 201):
            raise RuntimeError(f"document upload failed: HTTP {resp.status_code} {resp.text}")
        return resp.json() if resp.content else {"status": resp.status_code}
