using System.Net.Http.Headers;
using Datev.Sdk.Oauth;

namespace Datev.Sdk.Http;

public sealed record HttpLogEntry(
    string Timestamp,
    string Direction,
    string? Method = null,
    string? Url = null,
    int? Status = null,
    IReadOnlyDictionary<string, string>? Headers = null,
    string? BodyPreview = null,
    string? TransactionId = null);

public sealed class DatevHttpClient
{
    private readonly string _oauthClientId;
    private readonly string _accessToken;
    private readonly HttpClient _http;
    private readonly bool _ownsHttp;
    private readonly Action<HttpLogEntry>? _logHook;
    private static readonly TimeZoneInfo Berlin =
        TimeZoneInfo.FindSystemTimeZoneById(
            OperatingSystem.IsWindows() ? "W. Europe Standard Time" : "Europe/Berlin");

    public DatevHttpClient(
        string oauthClientId,
        string accessToken,
        HttpClient? http = null,
        Action<HttpLogEntry>? logHook = null)
    {
        _oauthClientId = oauthClientId;
        _accessToken = accessToken;
        _ownsHttp = http is null;
        _http = http ?? new HttpClient { Timeout = TimeSpan.FromMinutes(2) };
        _logHook = logHook;
    }

    private static string Ts() =>
        TimeZoneInfo.ConvertTime(DateTimeOffset.UtcNow, Berlin).ToString("HH:mm:ss");

    public async Task<HttpResponseMessage> SendAsync(
        HttpMethod method,
        string url,
        HttpContent? content = null,
        IDictionary<string, string>? extraHeaders = null,
        bool logResponseBody = false,
        CancellationToken ct = default)
    {
        using var req = new HttpRequestMessage(method, url) { Content = content };
        req.Headers.Authorization = new AuthenticationHeaderValue("Bearer", _accessToken);
        req.Headers.TryAddWithoutValidation("X-DATEV-Client-Id", _oauthClientId);
        if (extraHeaders is not null)
        {
            foreach (var h in extraHeaders)
                req.Headers.TryAddWithoutValidation(h.Key, h.Value);
        }

        var reqHeaders = new Dictionary<string, string> { ["Authorization"] = "Bearer ***", ["X-DATEV-Client-Id"] = _oauthClientId };
        _logHook?.Invoke(new HttpLogEntry(Ts(), "request", method.Method, url, Headers: Pkce.RedactHeaders(reqHeaders)));

        var resp = await _http.SendAsync(req, ct);
        var rh = resp.Headers.Concat(resp.Content.Headers)
            .ToDictionary(h => h.Key, h => string.Join(",", h.Value), StringComparer.OrdinalIgnoreCase);
        string? body = null;
        if (logResponseBody || (int)resp.StatusCode >= 400)
        {
            var text = await resp.Content.ReadAsStringAsync(ct);
            body = text.Length <= 4000 ? text : text[..4000];
        }
        rh.TryGetValue("X-Global-Transaction-ID", out var tx);
        _logHook?.Invoke(new HttpLogEntry(Ts(), "response", method.Method, url, (int)resp.StatusCode, Pkce.RedactHeaders(rh), body, tx));
        return resp;
    }
}
