package de.datev.sdk;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** Transient PKCE state between authorize and callback. */
public final class AuthorizeSession {

  private final String serviceKey;
  private final String codeVerifier;
  private final String state;
  private final String nonce;
  private final List<String> scopes;
  private final TokenKind tokenKind;
  private final String bestand;

  public AuthorizeSession(
      String serviceKey,
      String codeVerifier,
      String state,
      String nonce,
      List<String> scopes,
      TokenKind tokenKind,
      String bestand) {
    this.serviceKey = serviceKey;
    this.codeVerifier = codeVerifier;
    this.state = state;
    this.nonce = nonce;
    this.scopes =
        scopes == null
            ? List.of()
            : Collections.unmodifiableList(new ArrayList<>(scopes));
    this.tokenKind = tokenKind == null ? TokenKind.SHORT : tokenKind;
    this.bestand = bestand;
  }

  public String serviceKey() {
    return serviceKey;
  }

  public String codeVerifier() {
    return codeVerifier;
  }

  public String state() {
    return state;
  }

  public String nonce() {
    return nonce;
  }

  public List<String> scopes() {
    return scopes;
  }

  public TokenKind tokenKind() {
    return tokenKind;
  }

  public String bestand() {
    return bestand;
  }
}
