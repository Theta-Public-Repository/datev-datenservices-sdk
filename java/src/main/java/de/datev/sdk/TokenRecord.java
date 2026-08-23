package de.datev.sdk;

import java.time.Instant;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** Persisted connection / token state for one data service. */
public final class TokenRecord {

  private final String serviceKey;
  private Environment environment = Environment.SANDBOX;
  private TokenKind tokenKind = TokenKind.SHORT;
  private String accessToken;
  private String refreshToken;
  private Instant accessExpiresAt;
  private Instant refreshExpiresAt;
  private List<String> scopes = List.of();
  private String issuedByName;
  private String issuedByEmail;
  /** e.g. 12345-67890 for long RT — from GET /clients or host app settings. */
  private String bestand;
  private Instant accessConfirmedAt;
  private ConnectionStatus status = ConnectionStatus.DISCONNECTED;

  public TokenRecord(String serviceKey) {
    if (serviceKey == null || serviceKey.isBlank()) {
      throw new IllegalArgumentException("serviceKey is required");
    }
    this.serviceKey = serviceKey;
  }

  public String getServiceKey() {
    return serviceKey;
  }

  public Environment getEnvironment() {
    return environment;
  }

  public void setEnvironment(Environment environment) {
    this.environment = environment;
  }

  public TokenKind getTokenKind() {
    return tokenKind;
  }

  public void setTokenKind(TokenKind tokenKind) {
    this.tokenKind = tokenKind;
  }

  public String getAccessToken() {
    return accessToken;
  }

  public void setAccessToken(String accessToken) {
    this.accessToken = accessToken;
  }

  public String getRefreshToken() {
    return refreshToken;
  }

  public void setRefreshToken(String refreshToken) {
    this.refreshToken = refreshToken;
  }

  public Instant getAccessExpiresAt() {
    return accessExpiresAt;
  }

  public void setAccessExpiresAt(Instant accessExpiresAt) {
    this.accessExpiresAt = accessExpiresAt;
  }

  public Instant getRefreshExpiresAt() {
    return refreshExpiresAt;
  }

  public void setRefreshExpiresAt(Instant refreshExpiresAt) {
    this.refreshExpiresAt = refreshExpiresAt;
  }

  public List<String> getScopes() {
    return scopes;
  }

  public void setScopes(List<String> scopes) {
    this.scopes =
        scopes == null
            ? List.of()
            : Collections.unmodifiableList(new ArrayList<>(scopes));
  }

  public String getIssuedByName() {
    return issuedByName;
  }

  public void setIssuedByName(String issuedByName) {
    this.issuedByName = issuedByName;
  }

  public String getIssuedByEmail() {
    return issuedByEmail;
  }

  public void setIssuedByEmail(String issuedByEmail) {
    this.issuedByEmail = issuedByEmail;
  }

  public String getBestand() {
    return bestand;
  }

  public void setBestand(String bestand) {
    this.bestand = bestand;
  }

  public Instant getAccessConfirmedAt() {
    return accessConfirmedAt;
  }

  public void setAccessConfirmedAt(Instant accessConfirmedAt) {
    this.accessConfirmedAt = accessConfirmedAt;
  }

  public ConnectionStatus getStatus() {
    return status;
  }

  public void setStatus(ConnectionStatus status) {
    this.status = status;
  }
}
