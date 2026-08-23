namespace Datev.Sdk;

public enum EnvironmentKind
{
    Production,
    Sandbox
}

public enum TokenKind
{
    Short,
    Long
}

public enum ConnectionStatus
{
    Connected,
    Expiring,
    Disconnected
}

public static class DatevServiceKeys
{
    public const string Buchungsdatenservice = "buchungsdatenservice";
    public const string Belegbilderservice = "belegbilderservice";
    public const string Rechnungsdatenservice = "rechnungsdatenservice";
    public const string AccountingDataExchange = "accounting-data-exchange";
}

public sealed class TokenRecord
{
    public required string ServiceKey { get; init; }
    public EnvironmentKind Environment { get; init; } = EnvironmentKind.Sandbox;
    public TokenKind TokenKind { get; init; } = TokenKind.Short;
    public string? AccessToken { get; set; }
    public string? RefreshToken { get; set; }
    public DateTimeOffset? AccessExpiresAt { get; set; }
    public DateTimeOffset? RefreshExpiresAt { get; set; }
    public IReadOnlyList<string> Scopes { get; set; } = Array.Empty<string>();
    public string? IssuedByName { get; set; }
    public string? IssuedByEmail { get; set; }
    public string? Bestand { get; set; }
    public DateTimeOffset? AccessConfirmedAt { get; set; }
    public ConnectionStatus Status { get; set; } = ConnectionStatus.Disconnected;
}

public sealed class OAuthClientConfig
{
    public required string ClientId { get; init; }
    public required string ClientSecret { get; init; }
    public required string RedirectUri { get; init; }
    public EnvironmentKind Environment { get; init; } = EnvironmentKind.Sandbox;
}

public sealed class AuthorizeSession
{
    public required string ServiceKey { get; init; }
    public required string CodeVerifier { get; init; }
    public required string State { get; init; }
    public required string Nonce { get; init; }
    public required IReadOnlyList<string> Scopes { get; init; }
    public TokenKind TokenKind { get; init; } = TokenKind.Short;
    public string? Bestand { get; init; }
}
