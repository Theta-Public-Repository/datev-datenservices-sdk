package de.datev.sdk.oauth;

import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.security.SecureRandom;
import java.util.Base64;
import java.util.LinkedHashMap;
import java.util.Map;

/** PKCE S256 helpers + Basic Auth + header redaction. */
public final class Pkce {

  public static final int MIN_STATE_NONCE_LENGTH = 20;

  private static final SecureRandom RANDOM = new SecureRandom();

  private Pkce() {}

  public static String generateCodeVerifier() {
    return generateCodeVerifier(64);
  }

  public static String generateCodeVerifier(int length) {
    if (length < 43 || length > 128) {
      throw new IllegalArgumentException("PKCE code_verifier length must be 43..128");
    }
    byte[] bytes = new byte[length];
    RANDOM.nextBytes(bytes);
    String encoded = base64Url(bytes);
    return encoded.substring(0, length);
  }

  public static String codeChallengeS256(String verifier) {
    try {
      MessageDigest md = MessageDigest.getInstance("SHA-256");
      byte[] hash = md.digest(verifier.getBytes(StandardCharsets.US_ASCII));
      return base64Url(hash);
    } catch (NoSuchAlgorithmException e) {
      throw new IllegalStateException("SHA-256 not available", e);
    }
  }

  public static String generateNonce() {
    String n = base64Url(randomBytes(24));
    if (n.length() < MIN_STATE_NONCE_LENGTH) {
      throw new IllegalStateException("generated nonce shorter than DATEV minimum");
    }
    return n;
  }

  public static String generateState() {
    String s = base64Url(randomBytes(24));
    if (s.length() < MIN_STATE_NONCE_LENGTH) {
      throw new IllegalStateException("generated state shorter than DATEV minimum");
    }
    return s;
  }

  public static String basicAuthHeader(String clientId, String clientSecret) {
    String raw = clientId + ":" + clientSecret;
    String b64 = Base64.getEncoder().encodeToString(raw.getBytes(StandardCharsets.UTF_8));
    return "Basic " + b64;
  }

  /** Authorization → [REDACTED]; other headers unchanged. */
  public static Map<String, String> redactHeaders(Map<String, String> headers) {
    Map<String, String> out = new LinkedHashMap<>();
    if (headers == null) {
      return out;
    }
    for (Map.Entry<String, String> e : headers.entrySet()) {
      String key = e.getKey();
      if (key != null && key.equalsIgnoreCase("Authorization")) {
        out.put(key, "[REDACTED]");
      } else {
        out.put(key, e.getValue() == null ? "" : e.getValue());
      }
    }
    return out;
  }

  private static byte[] randomBytes(int n) {
    byte[] bytes = new byte[n];
    RANDOM.nextBytes(bytes);
    return bytes;
  }

  private static String base64Url(byte[] data) {
    return Base64.getUrlEncoder().withoutPadding().encodeToString(data);
  }
}
