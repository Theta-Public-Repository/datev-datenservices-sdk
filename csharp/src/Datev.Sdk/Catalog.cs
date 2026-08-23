namespace Datev.Sdk;

public sealed record ServiceDescriptor(
    string Key,
    string DisplayName,
    IReadOnlyList<string> FachScopes,
    string PlatformHostKey);

public static class Catalog
{
    public const string TokRevUiUrl = "https://apps.datev.de/tokrevui";
    public static readonly TimeSpan ExpiringThreshold = TimeSpan.FromHours(24);

    public static string Issuer(EnvironmentKind env) =>
        env == EnvironmentKind.Production
            ? "https://login.datev.de/openid"
            : "https://login.datev.de/openidsandbox";

    public static IReadOnlyDictionary<string, string> UrlFallbacks(EnvironmentKind env) =>
        env == EnvironmentKind.Production
            ? new Dictionary<string, string>
            {
                ["authorization"] = "https://login.datev.de/openid/authorize",
                ["token"] = "https://api.datev.de/token",
                ["revocation"] = "https://api.datev.de/revoke",
                ["userinfo"] = "https://api.datev.de/userinfo",
            }
            : new Dictionary<string, string>
            {
                ["authorization"] = "https://login.datev.de/openidsandbox/authorize",
                ["token"] = "https://sandbox-api.datev.de/token",
                ["revocation"] = "https://sandbox-api.datev.de/revoke",
                ["userinfo"] = "https://sandbox-api.datev.de/userinfo",
            };

    public static string PlatformHost(EnvironmentKind env, string key)
    {
        var map = env == EnvironmentKind.Production
            ? new Dictionary<string, string>
            {
                ["clients"] = "https://accounting-clients.api.datev.de/platform/v2",
                ["documents"] = "https://accounting-documents.api.datev.de/platform/v2",
                ["extf"] = "https://accounting-extf-files.api.datev.de/platform/v3",
                ["dxso"] = "https://accounting-dxso-jobs.api.datev.de/platform/v2",
                ["exchange"] = "https://accounting-data-exchange.api.datev.de/platform/v1",
            }
            : new Dictionary<string, string>
            {
                ["clients"] = "https://accounting-clients.api.datev.de/platform-sandbox/v2",
                ["documents"] = "https://accounting-documents.api.datev.de/platform-sandbox/v2",
                ["extf"] = "https://accounting-extf-files.api.datev.de/platform-sandbox/v3",
                ["dxso"] = "https://accounting-dxso-jobs.api.datev.de/platform-sandbox/v2",
                ["exchange"] = "https://accounting-data-exchange.api.datev.de/platform-sandbox/v1",
            };
        return map[key];
    }

    public static readonly IReadOnlyDictionary<string, ServiceDescriptor> Services =
        new Dictionary<string, ServiceDescriptor>
        {
            [DatevServiceKeys.Buchungsdatenservice] = new(
                DatevServiceKeys.Buchungsdatenservice,
                "Buchungsdatenservice",
                new[] { "datev:accounting:clients", "datev:accounting:extf-files" },
                "extf"),
            [DatevServiceKeys.Belegbilderservice] = new(
                DatevServiceKeys.Belegbilderservice,
                "Belegbilderservice",
                new[] { "datev:accounting:clients", "datev:accounting:documents" },
                "documents"),
            [DatevServiceKeys.Rechnungsdatenservice] = new(
                DatevServiceKeys.Rechnungsdatenservice,
                "Rechnungsdatenservice 1.0",
                new[] { "datev:accounting:clients", "datev:accounting:dxso-jobs" },
                "dxso"),
            [DatevServiceKeys.AccountingDataExchange] = new(
                DatevServiceKeys.AccountingDataExchange,
                "Accounting Data Exchange",
                new[] { "datev:accounting:clients", "datev:accounting:exchange" },
                "exchange"),
        };
}
