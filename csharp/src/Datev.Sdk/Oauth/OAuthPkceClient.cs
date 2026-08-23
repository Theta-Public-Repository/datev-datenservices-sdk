using System.Net.Http.Headers;
using System.Text;
using System.Text.Json;

namespace Datev.Sdk.Oauth;

public sealed class DiscoveryDocument
{
    public required string Issuer { get; init; }
    public required string AuthorizationEndpoint { get; init; }
    public required string TokenEndpoint { get; init; }
    public required string RevocationEndpoint { get; init; }
    public required string UserinfoEndpoint { get; init; }
}

public interface ITokenStore
{
    TokenRecord? Get(string serviceKey);
    void Save(TokenRecord record);
    void Delete(string serviceKey);
}

public sealed class InMemoryTokenStore : ITokenStore
{
    private readonly Dictionary<string, TokenRecord> _data = new();
    public TokenRecord? Get(string serviceKey) => _data.GetValueOrDefault(serviceKey);
    public void Save(TokenRecord record) => _data[record.ServiceKey] = record;
    public void Delete(string serviceKey) => _data.Remove(serviceKey);
}

public sealed class OAuthPkceClient : IDisposable
{
    private readonly OAuthClientConfig _config;
    private readonly ITokenStore _store;
    private readonly HttpClient _http;
    private readonly bool _ownsHttp;
    private DiscoveryDocument? _discovery;
    private readonly Dictionary<string, AuthorizeSession> _sessions = new();

    public OAuthPkceClient(OAuthClientConfig config, ITokenStore store, HttpClient? http = null)
    {
        config.EnsureValid();
        _config = config;
        _store = store;
        _ownsHttp = http is null;
        _http = http ?? new HttpClient { Timeout = TimeSpan.FromSeconds(60) };
    }

    public static IReadOnlyList<string> BuildScopes(string serviceKey, TokenKind kind, string? bestand = null)
    {
        if (!Catalog.Services.TryGetValue(serviceKey, out var desc))
            throw new ArgumentException("unknown service", nameof(serviceKey));
        var scopes = new List<string> { "openid", "profile" };
        scopes.AddRange(desc.FachScopes);
        if (kind == TokenKind.Long)
        {
            if (string.IsNullOrWhiteSpace(bestand))
                throw new ArgumentException(
                    "bestand required for long-lived tokens — obtain it from GET /clients or your host app settings after the customer is known");
            scopes.Add("offline_access");
            scopes.Add($"datev:iam:client:{bestand}");
        }
        return scopes.Distinct().ToList();
    }

    public async Task<DiscoveryDocument> GetDiscoveryAsync(CancellationToken ct = default)
    {
        if (_discovery is not null) return _discovery;
        var issuer = Catalog.Issuer(_config.Environment);
        var fb = Catalog.UrlFallbacks(_config.Environment);
        try
        {
            var json = await _http.GetStringAsync($"{issuer}/.well-known/openid-configuration", ct);
            using var doc = JsonDocument.Parse(json);
            var root = doc.RootElement;
            _discovery = new DiscoveryDocument
            {
                Issuer = root.TryGetProperty("issuer", out var i) ? i.GetString()! : issuer,
                AuthorizationEndpoint = root.GetProperty("authorization_endpoint").GetString()!,
                TokenEndpoint = root.GetProperty("token_endpoint").GetString()!,
                RevocationEndpoint = root.TryGetProperty("revocation_endpoint", out var r)
                    ? r.GetString()! : fb["revocation"],
                UserinfoEndpoint = root.TryGetProperty("userinfo_endpoint", out var u)
                    ? u.GetString()! : fb["userinfo"],
            };
        }
        catch
        {
            _discovery = new DiscoveryDocument
            {
                Issuer = issuer,
                AuthorizationEndpoint = fb["authorization"],
                TokenEndpoint = fb["token"],
                RevocationEndpoint = fb["revocation"],
                UserinfoEndpoint = fb["userinfo"],
            };
        }
        return _discovery;
    }

    public async Task<(string Url, AuthorizeSession Session)> StartAuthorizeAsync(
        string serviceKey,
        TokenKind tokenKind = TokenKind.Short,
        string? bestand = null,
        CancellationToken ct = default)
    {
        var disc = await GetDiscoveryAsync(ct);
        var verifier = Pkce.GenerateCodeVerifier();
        var challenge = Pkce.CodeChallengeS256(verifier);
        var state = Pkce.GenerateState();
        var nonce = Pkce.GenerateNonce();
        var scopes = BuildScopes(serviceKey, tokenKind, bestand);
        var session = new AuthorizeSession
        {
            ServiceKey = serviceKey,
            CodeVerifier = verifier,
            State = state,
            Nonce = nonce,
            Scopes = scopes,
            TokenKind = tokenKind,
            Bestand = bestand,
        };
        _sessions[state] = session;
        var q = new Dictionary<string, string>
        {
            ["client_id"] = _config.ClientId,
            ["response_type"] = "code",
            ["redirect_uri"] = _config.RedirectUri,
            ["scope"] = string.Join(' ', scopes),
            ["state"] = state,
            ["nonce"] = nonce,
            ["code_challenge"] = challenge,
            ["code_challenge_method"] = "S256",
            ["enableWindowsSso"] = "true",
        };
        var url = disc.AuthorizationEndpoint + "?" + await new FormUrlEncodedContent(q).ReadAsStringAsync(ct);
        return (url, session);
    }

    public async Task<TokenRecord> CompleteCallbackAsync(string code, string state, CancellationToken ct = default)
    {
        if (!_sessions.Remove(state, out var session))
            throw new InvalidOperationException("unknown or expired OAuth state");
        var disc = await GetDiscoveryAsync(ct);

        var existing = _store.Get(session.ServiceKey);
        if (!string.IsNullOrEmpty(existing?.RefreshToken))
        {
            try { await RevokeRawAsync(disc, existing!.RefreshToken!, ct); } catch { /* best effort */ }
        }

        using var content = new FormUrlEncodedContent(new Dictionary<string, string>
        {
            ["grant_type"] = "authorization_code",
            ["code"] = code,
            ["redirect_uri"] = _config.RedirectUri,
            ["code_verifier"] = session.CodeVerifier,
        });
        using var req = new HttpRequestMessage(HttpMethod.Post, disc.TokenEndpoint) { Content = content };
        req.Headers.TryAddWithoutValidation("Authorization", Pkce.BasicAuthHeader(_config.ClientId, _config.ClientSecret));
        using var resp = await _http.SendAsync(req, ct);
        var body = await resp.Content.ReadAsStringAsync(ct);
        if (!resp.IsSuccessStatusCode)
            throw new InvalidOperationException($"token exchange failed: HTTP {(int)resp.StatusCode} {body}");
        using var json = JsonDocument.Parse(body);
        var root = json.RootElement;
        var now = DateTimeOffset.UtcNow;
        var at = root.GetProperty("access_token").GetString();
        string? name = null, email = null;
        if (!string.IsNullOrEmpty(at))
            (name, email) = await UserInfoAsync(disc, at!, ct);

        var record = new TokenRecord
        {
            ServiceKey = session.ServiceKey,
            Environment = _config.Environment,
            TokenKind = session.TokenKind,
            AccessToken = at,
            RefreshToken = root.TryGetProperty("refresh_token", out var rt) ? rt.GetString() : null,
            AccessExpiresAt = root.TryGetProperty("expires_in", out var ei)
                ? now.AddSeconds(ei.GetInt32()) : now.AddHours(1),
            RefreshExpiresAt = root.TryGetProperty("refresh_token_expires_in", out var rei)
                ? now.AddSeconds(rei.GetInt32()) : null,
            Scopes = session.Scopes,
            IssuedByName = name,
            IssuedByEmail = email,
            Bestand = session.Bestand,
            Status = ConnectionStatus.Disconnected,
        };
        _store.Save(record);
        return record;
    }

    public Task<TokenRecord> MarkShortConnectedAsync(string serviceKey, CancellationToken ct = default)
    {
        var record = _store.Get(serviceKey) ?? throw new InvalidOperationException("no token");
        record.AccessConfirmedAt = DateTimeOffset.UtcNow;
        record.Status = StatusHelper.DeriveStatus(true, record.RefreshExpiresAt, true);
        _store.Save(record);
        return Task.FromResult(record);
    }

    public async Task<TokenRecord> ConfirmAccessRightsAsync(
        string serviceKey,
        string clientId,
        string clientsBaseUrl,
        CancellationToken ct = default)
    {
        var record = _store.Get(serviceKey) ?? throw new InvalidOperationException("no token");
        if (string.IsNullOrEmpty(record.AccessToken))
            throw new InvalidOperationException("no access token");
        using var req = new HttpRequestMessage(HttpMethod.Get, $"{clientsBaseUrl.TrimEnd('/')}/clients/{clientId}");
        req.Headers.Authorization = new AuthenticationHeaderValue("Bearer", record.AccessToken);
        req.Headers.TryAddWithoutValidation("X-DATEV-Client-Id", _config.ClientId);
        using var resp = await _http.SendAsync(req, ct);
        if (!resp.IsSuccessStatusCode)
        {
            record.Status = ConnectionStatus.Disconnected;
            record.AccessConfirmedAt = null;
            _store.Save(record);
            throw new InvalidOperationException($"rights check failed: HTTP {(int)resp.StatusCode}");
        }
        record.AccessConfirmedAt = DateTimeOffset.UtcNow;
        record.Bestand = clientId;
        record.Status = StatusHelper.DeriveStatus(true, record.RefreshExpiresAt, true);
        _store.Save(record);
        return record;
    }

    public async Task<(bool Revoked, bool Deleted, string? Error)> DisconnectAsync(
        string serviceKey,
        CancellationToken ct = default)
    {
        var record = _store.Get(serviceKey);
        if (record is null)
            return (false, true, null);
        string? error = null;
        var revoked = false;
        var disc = await GetDiscoveryAsync(ct);
        if (!string.IsNullOrEmpty(record.RefreshToken))
        {
            try
            {
                await RevokeRawAsync(disc, record.RefreshToken!, ct);
                revoked = true;
            }
            catch (Exception ex)
            {
                error = ex.Message;
            }
        }
        _store.Delete(serviceKey);
        return (revoked, true, error);
    }

    private async Task RevokeRawAsync(DiscoveryDocument disc, string refreshToken, CancellationToken ct)
    {
        using var content = new FormUrlEncodedContent(new Dictionary<string, string>
        {
            ["token"] = refreshToken,
            ["token_type_hint"] = "refresh_token",
        });
        using var req = new HttpRequestMessage(HttpMethod.Post, disc.RevocationEndpoint) { Content = content };
        req.Headers.TryAddWithoutValidation("Authorization", Pkce.BasicAuthHeader(_config.ClientId, _config.ClientSecret));
        using var resp = await _http.SendAsync(req, ct);
        if (!resp.IsSuccessStatusCode)
            throw new InvalidOperationException($"revoke failed: HTTP {(int)resp.StatusCode}");
    }

    private async Task<(string? Name, string? Email)> UserInfoAsync(
        DiscoveryDocument disc, string accessToken, CancellationToken ct)
    {
        using var req = new HttpRequestMessage(HttpMethod.Get, disc.UserinfoEndpoint);
        req.Headers.Authorization = new AuthenticationHeaderValue("Bearer", accessToken);
        using var resp = await _http.SendAsync(req, ct);
        if (!resp.IsSuccessStatusCode) return (null, null);
        using var json = JsonDocument.Parse(await resp.Content.ReadAsStringAsync(ct));
        var root = json.RootElement;
        return (
            root.TryGetProperty("name", out var n) ? n.GetString() : null,
            root.TryGetProperty("email", out var e) ? e.GetString() : null);
    }

    public void Dispose()
    {
        if (_ownsHttp) _http.Dispose();
    }
}
