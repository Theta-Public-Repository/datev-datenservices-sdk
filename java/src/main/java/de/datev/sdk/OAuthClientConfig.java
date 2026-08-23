package de.datev.sdk;

/**
 * OAuth client settings from the DATEV Developer Portal.
 * {@code redirectUri} MUST be the exact static URI registered there — never assembled at runtime.
 */
public final class OAuthClientConfig {

  private final String clientId;
  private final String clientSecret;
  private final String redirectUri;
  private final Environment environment;

  public OAuthClientConfig(String clientId, String clientSecret, String redirectUri) {
    this(clientId, clientSecret, redirectUri, Environment.SANDBOX);
  }

  public OAuthClientConfig(
      String clientId, String clientSecret, String redirectUri, Environment environment) {
    RedirectUriRules.validateStatic(redirectUri);
    this.clientId = requireNonBlank(clientId, "clientId");
    this.clientSecret = requireNonBlank(clientSecret, "clientSecret");
    this.redirectUri = redirectUri.trim();
    this.environment = environment == null ? Environment.SANDBOX : environment;
  }

  public String clientId() {
    return clientId;
  }

  public String clientSecret() {
    return clientSecret;
  }

  public String redirectUri() {
    return redirectUri;
  }

  public Environment environment() {
    return environment;
  }

  private static String requireNonBlank(String value, String name) {
    if (value == null || value.isBlank()) {
      throw new IllegalArgumentException(name + " is required");
    }
    return value;
  }
}
