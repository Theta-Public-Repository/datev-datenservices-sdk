package de.datev.sdk;

import java.time.Duration;
import java.time.Instant;
import java.time.ZoneId;
import java.time.ZonedDateTime;
import java.time.format.DateTimeFormatter;
import java.util.ArrayList;
import java.util.List;

/** Connection ampel + Berlin time formatting. */
public final class StatusHelper {

  private static final ZoneId BERLIN = ZoneId.of("Europe/Berlin");
  private static final DateTimeFormatter BERLIN_FMT =
      DateTimeFormatter.ofPattern("dd.MM.yyyy HH:mm");

  private StatusHelper() {}

  /**
   * Ampel: connected | expiring (&lt;24h) | disconnected.
   *
   * @param now optional clock override for tests
   */
  public static ConnectionStatus deriveStatus(
      boolean hasRefreshToken,
      Instant refreshExpiresAt,
      boolean accessConfirmed,
      Instant now) {
    if (!hasRefreshToken || !accessConfirmed) {
      return ConnectionStatus.DISCONNECTED;
    }
    Instant n = now == null ? Instant.now() : now;
    if (refreshExpiresAt == null) {
      return ConnectionStatus.CONNECTED;
    }
    Duration remaining = Duration.between(n, refreshExpiresAt);
    if (remaining.isNegative() || remaining.isZero()) {
      return ConnectionStatus.DISCONNECTED;
    }
    if (remaining.compareTo(Catalog.EXPIRING_THRESHOLD) < 0) {
      return ConnectionStatus.EXPIRING;
    }
    return ConnectionStatus.CONNECTED;
  }

  public static ConnectionStatus deriveStatus(
      boolean hasRefreshToken, Instant refreshExpiresAt, boolean accessConfirmed) {
    return deriveStatus(hasRefreshToken, refreshExpiresAt, accessConfirmed, null);
  }

  /** MUST format: dd.MM.yyyy HH:mm in Europe/Berlin. */
  public static String formatBerlin(Instant dt) {
    if (dt == null) {
      return "";
    }
    ZonedDateTime local = dt.atZone(BERLIN);
    return BERLIN_FMT.format(local);
  }

  public static String humanizeRemaining(Instant dt, Instant now) {
    if (dt == null) {
      return "";
    }
    Instant n = now == null ? Instant.now() : now;
    long secs = Duration.between(n, dt).getSeconds();
    if (secs <= 0) {
      return "expired";
    }
    long years = secs / (365L * 24 * 3600);
    secs %= 365L * 24 * 3600;
    long months = secs / (30L * 24 * 3600);
    secs %= 30L * 24 * 3600;
    long days = secs / (24 * 3600);
    secs %= 24 * 3600;
    long hours = secs / 3600;
    long minutes = (secs % 3600) / 60;
    List<String> parts = new ArrayList<>();
    if (years > 0) {
      parts.add(years + " yr");
    }
    if (months > 0) {
      parts.add(months + " mo");
    }
    if (days > 0 && years == 0) {
      parts.add(days + " d");
    }
    if (hours > 0 && years == 0 && months == 0) {
      parts.add(hours + " h");
    }
    if (minutes > 0 && years == 0 && months == 0 && days == 0) {
      parts.add(minutes + " min");
    }
    if (parts.isEmpty()) {
      parts.add(minutes + " min");
    }
    return "in " + String.join(" ", parts);
  }

  public static String humanizeRemaining(Instant dt) {
    return humanizeRemaining(dt, null);
  }
}
