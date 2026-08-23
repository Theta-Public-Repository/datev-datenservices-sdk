from __future__ import annotations

from abc import ABC, abstractmethod
from pathlib import Path

from datev_sdk.models import DatevServiceKey, TokenRecord


class TokenStore(ABC):
    @abstractmethod
    def get(self, service_key: DatevServiceKey) -> TokenRecord | None: ...

    @abstractmethod
    def save(self, record: TokenRecord) -> None: ...

    @abstractmethod
    def delete(self, service_key: DatevServiceKey) -> None: ...


class InMemoryTokenStore(TokenStore):
    def __init__(self) -> None:
        self._data: dict[str, TokenRecord] = {}

    def get(self, service_key: DatevServiceKey) -> TokenRecord | None:
        return self._data.get(service_key)

    def save(self, record: TokenRecord) -> None:
        self._data[record.service_key] = record

    def delete(self, service_key: DatevServiceKey) -> None:
        self._data.pop(service_key, None)


class FileTokenStore(TokenStore):
    """JSON file store for local samples — encrypt at rest in production."""

    def __init__(self, path: str | Path) -> None:
        self.path = Path(path)
        self.path.parent.mkdir(parents=True, exist_ok=True)
        if not self.path.exists():
            self.path.write_text("{}", encoding="utf-8")

    def _load(self) -> dict:
        import json

        return json.loads(self.path.read_text(encoding="utf-8") or "{}")

    def _write(self, data: dict) -> None:
        import json

        self.path.write_text(json.dumps(data, indent=2, default=str), encoding="utf-8")

    def get(self, service_key: DatevServiceKey) -> TokenRecord | None:
        raw = self._load().get(service_key)
        return TokenRecord.model_validate(raw) if raw else None

    def save(self, record: TokenRecord) -> None:
        data = self._load()
        data[record.service_key] = record.model_dump(mode="json")
        self._write(data)

    def delete(self, service_key: DatevServiceKey) -> None:
        data = self._load()
        data.pop(service_key, None)
        self._write(data)
