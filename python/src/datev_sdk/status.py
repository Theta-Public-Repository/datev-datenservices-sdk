from __future__ import annotations

from datetime import datetime, timezone
from zoneinfo import ZoneInfo

from datev_sdk.catalog import EXPIRING_THRESHOLD_SECONDS
from datev_sdk.models import ConnectionStatus

BERLIN = ZoneInfo("Europe/Berlin")


def derive_status(
    has_refresh_token: bool,
    refresh_expires_at: datetime | None,
    access_confirmed: bool,
    *,
    now: datetime | None = None,
) -> ConnectionStatus:
    """Ampel: connected | expiring (<24h) | disconnected."""
    if not has_refresh_token:
        return ConnectionStatus.DISCONNECTED
    if not access_confirmed:
        return ConnectionStatus.DISCONNECTED
    now = now or datetime.now(timezone.utc)
    if refresh_expires_at is None:
        return ConnectionStatus.CONNECTED
    exp = refresh_expires_at
    if exp.tzinfo is None:
        exp = exp.replace(tzinfo=timezone.utc)
    remaining = (exp - now).total_seconds()
    if remaining <= 0:
        return ConnectionStatus.DISCONNECTED
    if remaining < EXPIRING_THRESHOLD_SECONDS:
        return ConnectionStatus.EXPIRING
    return ConnectionStatus.CONNECTED


def format_berlin(dt: datetime | None) -> str:
    """MUST format: dd.MM.yyyy HH:mm in Europe/Berlin."""
    if dt is None:
        return ""
    if dt.tzinfo is None:
        dt = dt.replace(tzinfo=timezone.utc)
    local = dt.astimezone(BERLIN)
    return local.strftime("%d.%m.%Y %H:%M")


def humanize_remaining(dt: datetime | None, *, now: datetime | None = None) -> str:
    if dt is None:
        return ""
    now = now or datetime.now(timezone.utc)
    if dt.tzinfo is None:
        dt = dt.replace(tzinfo=timezone.utc)
    secs = int((dt - now).total_seconds())
    if secs <= 0:
        return "expired"
    years, rem = divmod(secs, 365 * 24 * 3600)
    months, rem = divmod(rem, 30 * 24 * 3600)
    days, rem = divmod(rem, 24 * 3600)
    hours, rem = divmod(rem, 3600)
    minutes = rem // 60
    parts: list[str] = []
    if years:
        parts.append(f"{years} yr")
    if months:
        parts.append(f"{months} mo")
    if days and not years:
        parts.append(f"{days} d")
    if hours and not years and not months:
        parts.append(f"{hours} h")
    if minutes and not years and not months and not days:
        parts.append(f"{minutes} min")
    if not parts:
        parts.append(f"{minutes} min")
    return "in " + " ".join(parts)
