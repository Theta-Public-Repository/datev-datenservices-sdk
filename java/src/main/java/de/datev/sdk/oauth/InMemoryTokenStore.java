package de.datev.sdk.oauth;

import de.datev.sdk.TokenRecord;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;

/** Simple in-process store — fine for samples and tests. */
public final class InMemoryTokenStore implements TokenStore {

  private final Map<String, TokenRecord> data = new ConcurrentHashMap<>();

  @Override
  public TokenRecord get(String serviceKey) {
    return data.get(serviceKey);
  }

  @Override
  public void save(TokenRecord record) {
    data.put(record.getServiceKey(), record);
  }

  @Override
  public void delete(String serviceKey) {
    data.remove(serviceKey);
  }
}
