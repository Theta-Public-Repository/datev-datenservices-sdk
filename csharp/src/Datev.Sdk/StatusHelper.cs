using System.Globalization;

namespace Datev.Sdk;

public static class StatusHelper
{
    private static readonly TimeZoneInfo Berlin =
        TimeZoneInfo.FindSystemTimeZoneById(
            OperatingSystem.IsWindows() ? "W. Europe Standard Time" : "Europe/Berlin");

    public static ConnectionStatus DeriveStatus(
        bool hasRefreshToken,
        DateTimeOffset? refreshExpiresAt,
        bool accessConfirmed,
        DateTimeOffset? now = null)
    {
        if (!hasRefreshToken || !accessConfirmed)
            return ConnectionStatus.Disconnected;
        var n = now ?? DateTimeOffset.UtcNow;
        if (refreshExpiresAt is null)
            return ConnectionStatus.Connected;
        var remaining = refreshExpiresAt.Value - n;
        if (remaining <= TimeSpan.Zero)
            return ConnectionStatus.Disconnected;
        if (remaining < Catalog.ExpiringThreshold)
            return ConnectionStatus.Expiring;
        return ConnectionStatus.Connected;
    }

    /// <summary>dd.MM.yyyy HH:mm in Europe/Berlin.</summary>
    public static string FormatBerlin(DateTimeOffset? dt)
    {
        if (dt is null) return "";
        var local = TimeZoneInfo.ConvertTime(dt.Value, Berlin);
        return local.ToString("dd.MM.yyyy HH:mm", CultureInfo.InvariantCulture);
    }

    public static string HumanizeRemaining(DateTimeOffset? dt, DateTimeOffset? now = null)
    {
        if (dt is null) return "";
        var n = now ?? DateTimeOffset.UtcNow;
        var secs = (int)(dt.Value - n).TotalSeconds;
        if (secs <= 0) return "expired";
        var years = secs / (365 * 24 * 3600);
        secs %= 365 * 24 * 3600;
        var months = secs / (30 * 24 * 3600);
        secs %= 30 * 24 * 3600;
        var days = secs / (24 * 3600);
        secs %= 24 * 3600;
        var hours = secs / 3600;
        var minutes = (secs % 3600) / 60;
        var parts = new List<string>();
        if (years > 0) parts.Add($"{years} yr");
        if (months > 0) parts.Add($"{months} mo");
        if (days > 0 && years == 0) parts.Add($"{days} d");
        if (hours > 0 && years == 0 && months == 0) parts.Add($"{hours} h");
        if (minutes > 0 && years == 0 && months == 0 && days == 0) parts.Add($"{minutes} min");
        if (parts.Count == 0) parts.Add($"{minutes} min");
        return "in " + string.Join(" ", parts);
    }
}
