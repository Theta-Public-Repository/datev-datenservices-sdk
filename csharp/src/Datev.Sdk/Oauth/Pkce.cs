using System.Security.Cryptography;
using System.Text;

namespace Datev.Sdk.Oauth;

public static class Pkce
{
    public const int MinStateNonceLength = 20;

    public static string GenerateCodeVerifier(int length = 64)
    {
        if (length is < 43 or > 128)
            throw new ArgumentOutOfRangeException(nameof(length));
        var bytes = RandomNumberGenerator.GetBytes(length);
        return Base64Url(bytes)[..length];
    }

    public static string CodeChallengeS256(string verifier)
    {
        var hash = SHA256.HashData(Encoding.ASCII.GetBytes(verifier));
        return Base64Url(hash);
    }

    public static string GenerateNonce()
    {
        var n = Base64Url(RandomNumberGenerator.GetBytes(24));
        if (n.Length < MinStateNonceLength)
            throw new InvalidOperationException("nonce too short");
        return n;
    }

    public static string GenerateState()
    {
        var s = Base64Url(RandomNumberGenerator.GetBytes(24));
        if (s.Length < MinStateNonceLength)
            throw new InvalidOperationException("state too short");
        return s;
    }

    public static string BasicAuthHeader(string clientId, string clientSecret)
    {
        var raw = Encoding.UTF8.GetBytes($"{clientId}:{clientSecret}");
        return "Basic " + Convert.ToBase64String(raw);
    }

    public static Dictionary<string, string> RedactHeaders(IEnumerable<KeyValuePair<string, IEnumerable<string>>> headers)
    {
        var outDict = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
        foreach (var h in headers)
        {
            outDict[h.Key] = h.Key.Equals("Authorization", StringComparison.OrdinalIgnoreCase)
                ? "[REDACTED]"
                : string.Join(",", h.Value);
        }
        return outDict;
    }

    public static Dictionary<string, string> RedactHeaders(IDictionary<string, string> headers)
    {
        var outDict = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
        foreach (var h in headers)
            outDict[h.Key] = h.Key.Equals("Authorization", StringComparison.OrdinalIgnoreCase)
                ? "[REDACTED]"
                : h.Value;
        return outDict;
    }

    private static string Base64Url(byte[] data) =>
        Convert.ToBase64String(data).TrimEnd('=').Replace('+', '-').Replace('/', '_');
}
