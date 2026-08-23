using Datev.Sdk;
using Datev.Sdk.Oauth;
using Datev.Sdk.Services;

internal static class Program
{
    public static async Task Main()
    {
        var clientId = System.Environment.GetEnvironmentVariable("DATEV_CLIENT_ID")
            ?? throw new InvalidOperationException("DATEV_CLIENT_ID missing");
        var clientSecret = System.Environment.GetEnvironmentVariable("DATEV_CLIENT_SECRET")
            ?? throw new InvalidOperationException("DATEV_CLIENT_SECRET missing");
        var redirect = System.Environment.GetEnvironmentVariable("DATEV_REDIRECT_URI")
            ?? "http://localhost:8765/callback";

        using var oauth = new OAuthPkceClient(
            new OAuthClientConfig
            {
                ClientId = clientId,
                ClientSecret = clientSecret,
                RedirectUri = redirect,
                Environment = EnvironmentKind.Sandbox,
            },
            new InMemoryTokenStore());

        var (url, _) = await oauth.StartAuthorizeAsync(DatevServiceKeys.Buchungsdatenservice);
        Console.WriteLine("Open in browser:");
        Console.WriteLine(url);
        Console.WriteLine("Paste the full redirect URL (or code&state query):");
        var line = Console.ReadLine() ?? "";
        var query = line.Contains('?', StringComparison.Ordinal)
            ? line[(line.IndexOf('?') + 1)..]
            : line;

        string? authCode = null;
        string? authState = null;
        foreach (var part in query.Split('&', StringSplitOptions.RemoveEmptyEntries))
        {
            var kv = part.Split('=', 2);
            if (kv.Length != 2)
            {
                continue;
            }

            if (kv[0] == "code")
            {
                authCode = Uri.UnescapeDataString(kv[1]);
            }

            if (kv[0] == "state")
            {
                authState = Uri.UnescapeDataString(kv[1]);
            }
        }

        if (string.IsNullOrEmpty(authCode) || string.IsNullOrEmpty(authState))
        {
            throw new InvalidOperationException("code/state missing");
        }

        var record = await oauth.CompleteCallbackAsync(authCode, authState);
        record = await oauth.MarkShortConnectedAsync(record.ServiceKey);
        Console.WriteLine(
            $"Status={record.Status} until={StatusHelper.FormatBerlin(record.RefreshExpiresAt)} by={record.IssuedByName}");
        Console.WriteLine($"tokrevui: {Catalog.TokRevUiUrl}");

        var svc = new BuchungsdatenserviceClient(record, clientId);
        var clients = await svc.ListClientsAsync();
        Console.WriteLine($"Clients payload chars={clients.ToString().Length}");

        var disc = await oauth.DisconnectAsync(record.ServiceKey);
        Console.WriteLine($"Disconnect revoked={disc.Revoked} deleted={disc.Deleted} err={disc.Error}");
    }
}
