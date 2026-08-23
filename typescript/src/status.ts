import { EXPIRING_THRESHOLD_SECONDS } from './catalog.js';
import type { ConnectionStatus } from './models.js';

/** Ampel: connected | expiring (&lt;24h) | disconnected. */
export function deriveStatus(
  hasRefreshToken: boolean,
  refreshExpiresAt: Date | null | undefined,
  accessConfirmed: boolean,
  now: Date = new Date(),
): ConnectionStatus {
  if (!hasRefreshToken) return 'disconnected';
  if (!accessConfirmed) return 'disconnected';
  if (refreshExpiresAt == null) return 'connected';
  const remaining = (refreshExpiresAt.getTime() - now.getTime()) / 1000;
  if (remaining <= 0) return 'disconnected';
  if (remaining < EXPIRING_THRESHOLD_SECONDS) return 'expiring';
  return 'connected';
}

/** MUST format: dd.MM.yyyy HH:mm in Europe/Berlin. */
export function formatBerlin(dt: Date | null | undefined): string {
  if (dt == null) return '';
  const parts = new Intl.DateTimeFormat('en-GB', {
    timeZone: 'Europe/Berlin',
    day: '2-digit',
    month: '2-digit',
    year: 'numeric',
    hour: '2-digit',
    minute: '2-digit',
    hourCycle: 'h23',
  }).formatToParts(dt);

  const get = (type: Intl.DateTimeFormatPartTypes): string =>
    parts.find((p) => p.type === type)?.value ?? '';

  return `${get('day')}.${get('month')}.${get('year')} ${get('hour')}:${get('minute')}`;
}

export function humanizeRemaining(
  dt: Date | null | undefined,
  now: Date = new Date(),
): string {
  if (dt == null) return '';
  let secs = Math.floor((dt.getTime() - now.getTime()) / 1000);
  if (secs <= 0) return 'expired';

  const years = Math.floor(secs / (365 * 24 * 3600));
  secs %= 365 * 24 * 3600;
  const months = Math.floor(secs / (30 * 24 * 3600));
  secs %= 30 * 24 * 3600;
  const days = Math.floor(secs / (24 * 3600));
  secs %= 24 * 3600;
  const hours = Math.floor(secs / 3600);
  const minutes = Math.floor((secs % 3600) / 60);

  const parts: string[] = [];
  if (years) parts.push(`${years} yr`);
  if (months) parts.push(`${months} mo`);
  if (days && !years) parts.push(`${days} d`);
  if (hours && !years && !months) parts.push(`${hours} h`);
  if (minutes && !years && !months && !days) parts.push(`${minutes} min`);
  if (parts.length === 0) parts.push(`${minutes} min`);
  return 'in ' + parts.join(' ');
}
