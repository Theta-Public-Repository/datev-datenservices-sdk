using System.Net.Http.Headers;
using System.Text;
using System.Text.Json;
using Datev.Sdk.Http;

namespace Datev.Sdk.Services;

public abstract class DatevServiceBase
{
    protected readonly TokenRecord Record;
    protected readonly DatevHttpClient Http;
    protected readonly EnvironmentKind Env;

    protected DatevServiceBase(TokenRecord record, string oauthClientId, Action<HttpLogEntry>? logHook = null)
    {
        Record = record;
        Env = record.Environment;
        if (string.IsNullOrEmpty(record.AccessToken))
            throw new ArgumentException("access_token required");
        Http = new DatevHttpClient(oauthClientId, record.AccessToken!, logHook: logHook);
    }

    protected string Host(string key) => Catalog.PlatformHost(Env, key);

    public async Task<JsonElement> ListClientsAsync(CancellationToken ct = default)
    {
        var url = $"{Host("clients")}/clients";
        using var resp = await Http.SendAsync(HttpMethod.Get, url, ct: ct);
        var body = await resp.Content.ReadAsStringAsync(ct);
        if (!resp.IsSuccessStatusCode)
            throw new InvalidOperationException($"list clients failed: HTTP {(int)resp.StatusCode} {body}");
        return JsonDocument.Parse(body).RootElement.Clone();
    }
}

public sealed class BuchungsdatenserviceClient : DatevServiceBase
{
    public BuchungsdatenserviceClient(TokenRecord record, string oauthClientId, Action<HttpLogEntry>? logHook = null)
        : base(record, oauthClientId, logHook) { }

    public async Task<Dictionary<string, string?>> ImportExtfAsync(
        string clientId, string filename, byte[] content, CancellationToken ct = default)
    {
        if (!filename.StartsWith("EXTF_", StringComparison.Ordinal) || !filename.EndsWith(".csv", StringComparison.Ordinal))
            throw new ArgumentException("filename must match EXTF_*.csv");
        var url = $"{Host("extf")}/clients/{clientId}/extf-files/import";
        using var httpContent = new ByteArrayContent(content);
        httpContent.Headers.ContentType = new MediaTypeHeaderValue("application/octet-stream");
        httpContent.Headers.TryAddWithoutValidation("Filename", filename);
        using var resp = await Http.SendAsync(HttpMethod.Post, url, httpContent, ct: ct);
        var body = await resp.Content.ReadAsStringAsync(ct);
        if ((int)resp.StatusCode is not (200 or 202))
            throw new InvalidOperationException($"EXTF import failed: HTTP {(int)resp.StatusCode} {body}");
        return new Dictionary<string, string?>
        {
            ["status"] = ((int)resp.StatusCode).ToString(),
            ["location"] = resp.Headers.Location?.ToString(),
            ["transaction_id"] = resp.Headers.TryGetValues("X-Global-Transaction-ID", out var v) ? v.FirstOrDefault() : null,
        };
    }

    public async Task<JsonElement> GetExtfJobAsync(string clientId, string jobId, CancellationToken ct = default)
    {
        var url = $"{Host("extf")}/clients/{clientId}/extf-files/jobs/{jobId}";
        using var resp = await Http.SendAsync(HttpMethod.Get, url, logResponseBody: true, ct: ct);
        var body = await resp.Content.ReadAsStringAsync(ct);
        if (!resp.IsSuccessStatusCode)
            throw new InvalidOperationException($"EXTF job failed: HTTP {(int)resp.StatusCode} {body}");
        return JsonDocument.Parse(body).RootElement.Clone();
    }
}

public sealed class BelegbilderserviceClient : DatevServiceBase
{
    public BelegbilderserviceClient(TokenRecord record, string oauthClientId, Action<HttpLogEntry>? logHook = null)
        : base(record, oauthClientId, logHook) { }

    public async Task<JsonElement> UploadDocumentAsync(
        string clientId, string filename, byte[] content, string contentType = "application/pdf", CancellationToken ct = default)
    {
        var url = $"{Host("documents")}/clients/{clientId}/documents";
        using var httpContent = new ByteArrayContent(content);
        httpContent.Headers.ContentType = new MediaTypeHeaderValue(contentType);
        httpContent.Headers.TryAddWithoutValidation("Filename", filename);
        using var resp = await Http.SendAsync(HttpMethod.Post, url, httpContent, ct: ct);
        var body = await resp.Content.ReadAsStringAsync(ct);
        if ((int)resp.StatusCode is not (200 or 201))
            throw new InvalidOperationException($"upload failed: HTTP {(int)resp.StatusCode} {body}");
        return string.IsNullOrWhiteSpace(body)
            ? default
            : JsonDocument.Parse(body).RootElement.Clone();
    }
}

public sealed class RechnungsdatenserviceClient : DatevServiceBase
{
    public RechnungsdatenserviceClient(TokenRecord record, string oauthClientId, Action<HttpLogEntry>? logHook = null)
        : base(record, oauthClientId, logHook) { }

    public async Task<JsonElement> CreateDxsoJobAsync(string clientId, string jsonPayload, CancellationToken ct = default)
    {
        var url = $"{Host("dxso")}/clients/{clientId}/dxso-jobs";
        using var content = new StringContent(jsonPayload, Encoding.UTF8, "application/json");
        using var resp = await Http.SendAsync(HttpMethod.Post, url, content, ct: ct);
        var body = await resp.Content.ReadAsStringAsync(ct);
        if ((int)resp.StatusCode is not (200 or 201 or 202))
            throw new InvalidOperationException($"DXSO create failed: HTTP {(int)resp.StatusCode} {body}");
        return JsonDocument.Parse(body).RootElement.Clone();
    }

    public async Task<JsonElement> GetDxsoJobAsync(string clientId, string jobId, CancellationToken ct = default)
    {
        var url = $"{Host("dxso")}/clients/{clientId}/dxso-jobs/{jobId}";
        using var resp = await Http.SendAsync(HttpMethod.Get, url, logResponseBody: true, ct: ct);
        var body = await resp.Content.ReadAsStringAsync(ct);
        if (!resp.IsSuccessStatusCode)
            throw new InvalidOperationException($"DXSO status failed: HTTP {(int)resp.StatusCode} {body}");
        return JsonDocument.Parse(body).RootElement.Clone();
    }
}

public sealed class AccountingDataExchangeClient : DatevServiceBase
{
    public AccountingDataExchangeClient(TokenRecord record, string oauthClientId, Action<HttpLogEntry>? logHook = null)
        : base(record, oauthClientId, logHook) { }

    public async Task<JsonElement> StartExportAsync(string clientId, string jsonPayload, CancellationToken ct = default)
    {
        var url = $"{Host("exchange")}/clients/{clientId}/jobs";
        using var content = new StringContent(jsonPayload, Encoding.UTF8, "application/json");
        using var resp = await Http.SendAsync(HttpMethod.Post, url, content, ct: ct);
        var body = await resp.Content.ReadAsStringAsync(ct);
        if ((int)resp.StatusCode is not (200 or 201 or 202))
            throw new InvalidOperationException($"export start failed: HTTP {(int)resp.StatusCode} {body}");
        return JsonDocument.Parse(body).RootElement.Clone();
    }

    public async Task<JsonElement> GetJobAsync(string clientId, string jobId, CancellationToken ct = default)
    {
        var url = $"{Host("exchange")}/clients/{clientId}/jobs/{jobId}";
        using var resp = await Http.SendAsync(HttpMethod.Get, url, logResponseBody: true, ct: ct);
        var body = await resp.Content.ReadAsStringAsync(ct);
        if (!resp.IsSuccessStatusCode)
            throw new InvalidOperationException($"export status failed: HTTP {(int)resp.StatusCode} {body}");
        return JsonDocument.Parse(body).RootElement.Clone();
    }
}
