package de.datev.sdk.oauth;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;
import de.datev.sdk.AuthorizeSession;
import de.datev.sdk.Catalog;
import de.datev.sdk.ConnectionStatus;
import de.datev.sdk.Environment;
import de.datev.sdk.OAuthClientConfig;
import de.datev.sdk.ServiceDescriptor;
import de.datev.sdk.StatusHelper;
import de.datev.sdk.TokenKind;
import de.datev.sdk.TokenRecord;
import java.io.IOException;
import java.net.URI;
import java.net.URLEncoder;
import java.net.http.HttpClient;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;
import java.nio.charset.StandardCharsets;
import java.time.Duration;
import java.time.Instant;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Objects;
import java.util.concurrent.ConcurrentHashMap;

/** DATEV Authorization Code + PKCE + revoke + userinfo + refresh. */
public final class OAuthPkceClient implements AutoCloseable {

  private static final ObjectMapper MAPPER = new ObjectMapper();

  private final OAuthClientConfig config;
  private final TokenStore store;
  private final HttpClient http;
  private final boolean ownsHttp;
  private DiscoveryDocument discovery;
  private final Map<String, AuthorizeSession> sessions = new ConcurrentHashMap<>();

  public OAuthPkceClient(OAuthClientConfig config, TokenStore store) {
    this(config, store, null);
  }

  public OAuthPkceClient(OAuthClientConfig config, TokenStore store, HttpClient http) {
    this.config = Objects.requireNonNull(config, "config");
    this.store = Objects.requireNonNull(store, "store");
    this.ownsHttp = http == null;
    this.http =
        http != null
            ? http
            : HttpClient.newBuilder().connectTimeout(Duration.ofSeconds(30)).build();
  }

  /** LONG tokens need a Bestand (from GET /clients or host app settings). */
  public static List<String> buildScopes(String serviceKey, TokenKind kind, String bestand) {
    ServiceDescriptor desc = Catalog.requireService(serviceKey);
    List<String> scopes = new ArrayList<>();
    scopes.add("openid");
    scopes.add("profile");
    scopes.addAll(desc.fachScopes());
    if (kind == TokenKind.LONG) {
      if (bestand == null || bestand.isBlank()) {
        throw new IllegalArgumentException(
            "bestand required for long-lived tokens — obtain it from GET /clients "
                + "or your host app settings after the customer is known; it is not a global SDK secret");
      }
      scopes.add("offline_access");
      scopes.add("datev:iam:client:" + bestand);
    }
    // unique, preserve order
    return new ArrayList<>(new LinkedHashSet<>(scopes));
  }

  public DiscoveryDocument discovery() throws IOException, InterruptedException {
    if (discovery != null) {
      return discovery;
    }
    Environment env = config.environment();
    String issuer = Catalog.issuer(env);
    Map<String, String> fb = Catalog.urlFallbacks(env);
    try {
      HttpRequest req =
          HttpRequest.newBuilder(URI.create(issuer + "/.well-known/openid-configuration"))
              .timeout(Duration.ofSeconds(30))
              .GET()
              .build();
      HttpResponse<String> resp = http.send(req, HttpResponse.BodyHandlers.ofString());
      if (resp.statusCode() >= 400) {
        throw new IOException("discovery HTTP " + resp.statusCode());
      }
      JsonNode root = MAPPER.readTree(resp.body());
      discovery =
          new DiscoveryDocument(
              textOr(root, "issuer", issuer),
              textOr(root, "authorization_endpoint", fb.get("authorization")),
              textOr(root, "token_endpoint", fb.get("token")),
              textOr(root, "revocation_endpoint", fb.get("revocation")),
              textOr(root, "userinfo_endpoint", fb.get("userinfo")));
    } catch (Exception e) {
      discovery =
          new DiscoveryDocument(
              issuer,
              fb.get("authorization"),
              fb.get("token"),
              fb.get("revocation"),
              fb.get("userinfo"));
    }
    return discovery;
  }

  public AuthorizeStart startAuthorize(String serviceKey) throws IOException, InterruptedException {
    return startAuthorize(serviceKey, TokenKind.SHORT, null);
  }

  public AuthorizeStart startAuthorize(String serviceKey, TokenKind tokenKind, String bestand)
      throws IOException, InterruptedException {
    DiscoveryDocument disc = discovery();
    String verifier = Pkce.generateCodeVerifier();
    String challenge = Pkce.codeChallengeS256(verifier);
    String state = Pkce.generateState();
    String nonce = Pkce.generateNonce();
    List<String> scopes = buildScopes(serviceKey, tokenKind, bestand);
    AuthorizeSession session =
        new AuthorizeSession(serviceKey, verifier, state, nonce, scopes, tokenKind, bestand);
    sessions.put(state, session);

    Map<String, String> params = new LinkedHashMap<>();
    params.put("client_id", config.clientId());
    params.put("response_type", "code");
    params.put("redirect_uri", config.redirectUri());
    params.put("scope", String.join(" ", scopes));
    params.put("state", state);
    params.put("nonce", nonce);
    params.put("code_challenge", challenge);
    params.put("code_challenge_method", "S256");
    params.put("enableWindowsSso", "true");
    String url = disc.authorizationEndpoint() + "?" + formEncode(params);
    return new AuthorizeStart(url, session);
  }

  public TokenRecord completeCallback(String code, String state)
      throws IOException, InterruptedException {
    AuthorizeSession session = sessions.remove(state);
    if (session == null) {
      throw new IllegalStateException("unknown or expired OAuth state");
    }
    DiscoveryDocument disc = discovery();

    TokenRecord existing = store.get(session.serviceKey());
    if (existing != null && existing.getRefreshToken() != null && !existing.getRefreshToken().isBlank()) {
      try {
        revokeRaw(disc, existing.getRefreshToken());
      } catch (Exception ignored) {
        // best effort before storing a new RT
      }
    }

    Map<String, String> body = new LinkedHashMap<>();
    body.put("grant_type", "authorization_code");
    body.put("code", code);
    body.put("redirect_uri", config.redirectUri());
    body.put("code_verifier", session.codeVerifier());

    HttpRequest req =
        HttpRequest.newBuilder(URI.create(disc.tokenEndpoint()))
            .timeout(Duration.ofSeconds(60))
            .header("Authorization", Pkce.basicAuthHeader(config.clientId(), config.clientSecret()))
            .header("Content-Type", "application/x-www-form-urlencoded")
            .POST(HttpRequest.BodyPublishers.ofString(formEncode(body)))
            .build();
    HttpResponse<String> resp = http.send(req, HttpResponse.BodyHandlers.ofString());
    JsonNode data = parseJsonSafe(resp.body());
    if (resp.statusCode() >= 400) {
      throw new IllegalStateException(
          "token exchange failed: HTTP " + resp.statusCode() + " " + resp.body());
    }

    Instant now = Instant.now();
    int expiresIn = data.path("expires_in").asInt(3600);
    Instant atExp = now.plusSeconds(expiresIn);
    Instant rtExp = null;
    if (data.hasNonNull("refresh_token_expires_in")) {
      rtExp = now.plusSeconds(data.get("refresh_token_expires_in").asInt());
    }

    String accessToken = textOrNull(data, "access_token");
    String[] nameEmail = userinfo(disc, accessToken);

    TokenRecord record = new TokenRecord(session.serviceKey());
    record.setEnvironment(config.environment());
    record.setTokenKind(session.tokenKind());
    record.setAccessToken(accessToken);
    record.setRefreshToken(textOrNull(data, "refresh_token"));
    record.setAccessExpiresAt(atExp);
    record.setRefreshExpiresAt(rtExp);
    record.setScopes(session.scopes());
    record.setIssuedByName(nameEmail[0]);
    record.setIssuedByEmail(nameEmail[1]);
    record.setBestand(session.bestand());
    record.setAccessConfirmedAt(null);
    record.setStatus(ConnectionStatus.DISCONNECTED);
    store.save(record);
    return record;
  }

  /** Short-lived: mark connected after a successful authorize (no Bestand rights check). */
  public TokenRecord markShortConnected(String serviceKey) {
    TokenRecord record = store.get(serviceKey);
    if (record == null || record.getRefreshToken() == null || record.getRefreshToken().isBlank()) {
      throw new IllegalStateException("no token");
    }
    record.setAccessConfirmedAt(Instant.now());
    record.setStatus(StatusHelper.deriveStatus(true, record.getRefreshExpiresAt(), true));
    store.save(record);
    return record;
  }

  /**
   * Long-lived: GET clients/{id} must succeed before status=connected.
   */
  public TokenRecord confirmAccessRights(String serviceKey, String clientId, String clientsBaseUrl)
      throws IOException, InterruptedException {
    TokenRecord record = store.get(serviceKey);
    if (record == null || record.getAccessToken() == null || record.getAccessToken().isBlank()) {
      throw new IllegalStateException("no token");
    }
    String base = clientsBaseUrl.endsWith("/")
        ? clientsBaseUrl.substring(0, clientsBaseUrl.length() - 1)
        : clientsBaseUrl;
    String url = base + "/clients/" + clientId;
    HttpRequest req =
        HttpRequest.newBuilder(URI.create(url))
            .timeout(Duration.ofSeconds(60))
            .header("Authorization", "Bearer " + record.getAccessToken())
            .header("X-DATEV-Client-Id", config.clientId())
            .GET()
            .build();
    HttpResponse<String> resp = http.send(req, HttpResponse.BodyHandlers.ofString());
    if (resp.statusCode() >= 400) {
      record.setStatus(ConnectionStatus.DISCONNECTED);
      record.setAccessConfirmedAt(null);
      store.save(record);
      throw new IllegalStateException("rights check failed: HTTP " + resp.statusCode());
    }
    record.setAccessConfirmedAt(Instant.now());
    record.setBestand(clientId);
    record.setStatus(StatusHelper.deriveStatus(true, record.getRefreshExpiresAt(), true));
    store.save(record);
    return record;
  }

  public TokenRecord refresh(String serviceKey) throws IOException, InterruptedException {
    TokenRecord record = store.get(serviceKey);
    if (record == null || record.getRefreshToken() == null || record.getRefreshToken().isBlank()) {
      throw new IllegalStateException("no refresh token");
    }
    DiscoveryDocument disc = discovery();
    Map<String, String> body = new LinkedHashMap<>();
    body.put("grant_type", "refresh_token");
    body.put("refresh_token", record.getRefreshToken());

    HttpRequest req =
        HttpRequest.newBuilder(URI.create(disc.tokenEndpoint()))
            .timeout(Duration.ofSeconds(60))
            .header("Authorization", Pkce.basicAuthHeader(config.clientId(), config.clientSecret()))
            .header("Content-Type", "application/x-www-form-urlencoded")
            .POST(HttpRequest.BodyPublishers.ofString(formEncode(body)))
            .build();
    HttpResponse<String> resp = http.send(req, HttpResponse.BodyHandlers.ofString());
    JsonNode data = parseJsonSafe(resp.body());
    if (resp.statusCode() >= 400) {
      throw new IllegalStateException(
          "refresh failed: HTTP " + resp.statusCode() + " " + resp.body());
    }

    Instant now = Instant.now();
    if (data.hasNonNull("access_token")) {
      record.setAccessToken(data.get("access_token").asText());
    }
    // RT single-use: always take rotated refresh_token when present
    if (data.hasNonNull("refresh_token")) {
      record.setRefreshToken(data.get("refresh_token").asText());
    }
    if (data.hasNonNull("expires_in")) {
      record.setAccessExpiresAt(now.plusSeconds(data.get("expires_in").asInt()));
    }
    if (data.hasNonNull("refresh_token_expires_in")) {
      record.setRefreshExpiresAt(now.plusSeconds(data.get("refresh_token_expires_in").asInt()));
    }
    record.setStatus(
        StatusHelper.deriveStatus(
            record.getRefreshToken() != null && !record.getRefreshToken().isBlank(),
            record.getRefreshExpiresAt(),
            record.getAccessConfirmedAt() != null));
    store.save(record);
    return record;
  }

  /**
   * Revoke at DATEV first, then delete locally.
   * On revoke failure: still delete locally and return the error.
   */
  public DisconnectResult disconnect(String serviceKey) throws IOException, InterruptedException {
    TokenRecord record = store.get(serviceKey);
    if (record == null) {
      return new DisconnectResult(false, true, null);
    }
    boolean revoked = false;
    String error = null;
    DiscoveryDocument disc = discovery();
    if (record.getRefreshToken() != null && !record.getRefreshToken().isBlank()) {
      try {
        revokeRaw(disc, record.getRefreshToken());
        revoked = true;
      } catch (Exception ex) {
        error = ex.getMessage();
      }
    }
    store.delete(serviceKey);
    return new DisconnectResult(revoked, true, error);
  }

  private void revokeRaw(DiscoveryDocument disc, String refreshToken)
      throws IOException, InterruptedException {
    Map<String, String> body = new LinkedHashMap<>();
    body.put("token", refreshToken);
    body.put("token_type_hint", "refresh_token");
    HttpRequest req =
        HttpRequest.newBuilder(URI.create(disc.revocationEndpoint()))
            .timeout(Duration.ofSeconds(60))
            .header("Authorization", Pkce.basicAuthHeader(config.clientId(), config.clientSecret()))
            .header("Content-Type", "application/x-www-form-urlencoded")
            .POST(HttpRequest.BodyPublishers.ofString(formEncode(body)))
            .build();
    HttpResponse<String> resp = http.send(req, HttpResponse.BodyHandlers.ofString());
    if (resp.statusCode() >= 300) {
      throw new IllegalStateException("revoke failed: HTTP " + resp.statusCode());
    }
  }

  private String[] userinfo(DiscoveryDocument disc, String accessToken)
      throws IOException, InterruptedException {
    if (accessToken == null || accessToken.isBlank()) {
      return new String[] {null, null};
    }
    HttpRequest req =
        HttpRequest.newBuilder(URI.create(disc.userinfoEndpoint()))
            .timeout(Duration.ofSeconds(30))
            .header("Authorization", "Bearer " + accessToken)
            .GET()
            .build();
    HttpResponse<String> resp = http.send(req, HttpResponse.BodyHandlers.ofString());
    if (resp.statusCode() >= 400) {
      return new String[] {null, null};
    }
    JsonNode data = parseJsonSafe(resp.body());
    return new String[] {textOrNull(data, "name"), textOrNull(data, "email")};
  }

  private static String formEncode(Map<String, String> params) {
    StringBuilder sb = new StringBuilder();
    for (Map.Entry<String, String> e : params.entrySet()) {
      if (sb.length() > 0) {
        sb.append('&');
      }
      sb.append(URLEncoder.encode(e.getKey(), StandardCharsets.UTF_8));
      sb.append('=');
      sb.append(URLEncoder.encode(e.getValue() == null ? "" : e.getValue(), StandardCharsets.UTF_8));
    }
    return sb.toString();
  }

  private static String textOr(JsonNode root, String field, String fallback) {
    JsonNode n = root.get(field);
    if (n == null || n.isNull() || n.asText().isBlank()) {
      return fallback;
    }
    return n.asText();
  }

  private static String textOrNull(JsonNode root, String field) {
    if (root == null || !root.hasNonNull(field)) {
      return null;
    }
    return root.get(field).asText();
  }

  private static JsonNode parseJsonSafe(String body) throws IOException {
    if (body == null || body.isBlank()) {
      return MAPPER.createObjectNode();
    }
    return MAPPER.readTree(body);
  }

  @Override
  public void close() {
    // HttpClient has no close in Java 17; nothing to dispose when owned.
  }

  public record AuthorizeStart(String url, AuthorizeSession session) {}

  public record DisconnectResult(boolean revoked, boolean deleted, String error) {}
}
