package de.datev.sdk.oauth;

/** OpenID discovery document (with fallbacks applied by the loader). */
public final class DiscoveryDocument {

  private final String issuer;
  private final String authorizationEndpoint;
  private final String tokenEndpoint;
  private final String revocationEndpoint;
  private final String userinfoEndpoint;

  public DiscoveryDocument(
      String issuer,
      String authorizationEndpoint,
      String tokenEndpoint,
      String revocationEndpoint,
      String userinfoEndpoint) {
    this.issuer = issuer;
    this.authorizationEndpoint = authorizationEndpoint;
    this.tokenEndpoint = tokenEndpoint;
    this.revocationEndpoint = revocationEndpoint;
    this.userinfoEndpoint = userinfoEndpoint;
  }

  public String issuer() {
    return issuer;
  }

  public String authorizationEndpoint() {
    return authorizationEndpoint;
  }

  public String tokenEndpoint() {
    return tokenEndpoint;
  }

  public String revocationEndpoint() {
    return revocationEndpoint;
  }

  public String userinfoEndpoint() {
    return userinfoEndpoint;
  }
}
