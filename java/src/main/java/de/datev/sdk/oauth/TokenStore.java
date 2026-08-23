package de.datev.sdk.oauth;

import de.datev.sdk.TokenRecord;

/** Pluggable token persistence. */
public interface TokenStore {
  TokenRecord get(String serviceKey);

  void save(TokenRecord record);

  void delete(String serviceKey);
}
