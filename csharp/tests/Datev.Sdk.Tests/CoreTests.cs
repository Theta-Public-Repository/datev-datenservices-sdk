using Datev.Sdk;
using Datev.Sdk.Oauth;
using Xunit;

namespace Datev.Sdk.Tests;

public class CoreTests
{
    [Fact]
    public void Pkce_Lengths_Meet_Datev_Minimum()
    {
        var v = Pkce.GenerateCodeVerifier(64);
        Assert.InRange(v.Length, 43, 128);
        Assert.True(Pkce.CodeChallengeS256(v).Length >= 40);
        Assert.True(Pkce.GenerateState().Length >= 20);
        Assert.True(Pkce.GenerateNonce().Length >= 20);
    }

    [Fact]
    public void Redact_Removes_Authorization()
    {
        var h = Pkce.RedactHeaders(new Dictionary<string, string>
        {
            ["Authorization"] = "Bearer secret",
            ["X-DATEV-Client-Id"] = "abc",
        });
        Assert.Equal("[REDACTED]", h["Authorization"]);
        Assert.Equal("abc", h["X-DATEV-Client-Id"]);
    }

    [Fact]
    public void DeriveStatus_Boundaries()
    {
        var now = new DateTimeOffset(2026, 7, 29, 12, 0, 0, TimeSpan.Zero);
        Assert.Equal(ConnectionStatus.Disconnected, StatusHelper.DeriveStatus(false, null, true, now));
        Assert.Equal(ConnectionStatus.Disconnected, StatusHelper.DeriveStatus(true, null, false, now));
        Assert.Equal(ConnectionStatus.Connected, StatusHelper.DeriveStatus(true, now.AddDays(10), true, now));
        Assert.Equal(ConnectionStatus.Expiring, StatusHelper.DeriveStatus(true, now.AddHours(6), true, now));
        Assert.Equal(ConnectionStatus.Disconnected, StatusHelper.DeriveStatus(true, now.AddMinutes(-1), true, now));
    }

    [Fact]
    public void FormatBerlin_Exact()
    {
        var dt = new DateTimeOffset(2026, 3, 14, 8, 42, 0, TimeSpan.Zero);
        Assert.Equal("14.03.2026 09:42", StatusHelper.FormatBerlin(dt));
    }

    [Fact]
    public void RedirectUri_MustBeStatic()
    {
        RedirectUriRules.ValidateStatic("http://localhost:8765/callback");
        Assert.Throws<ArgumentException>(() =>
            RedirectUriRules.ValidateStatic("https://app.example/{tenant}/cb"));
    }

    [Fact]
    public async Task Disconnect_Deletes_Even_Without_Token()
    {
        var store = new InMemoryTokenStore();
        using var oauth = new OAuthPkceClient(
            new OAuthClientConfig
            {
                ClientId = "id",
                ClientSecret = "secret",
                RedirectUri = "http://localhost/callback",
            },
            store);
        var result = await oauth.DisconnectAsync("buchungsdatenservice");
        Assert.True(result.Deleted);
    }
}
