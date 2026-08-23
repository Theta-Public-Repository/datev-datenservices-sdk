package de.datev.sdk.services;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;
import de.datev.sdk.Catalog;
import de.datev.sdk.Environment;
import de.datev.sdk.TokenRecord;
import de.datev.sdk.http.DatevHttpClient;
import de.datev.sdk.http.HttpLogHook;
import java.io.IOException;
import java.net.http.HttpResponse;
import java.nio.charset.StandardCharsets;

/** Shared base: clients list + host resolution. */
public abstract class DatevServiceBase {

  protected static final ObjectMapper MAPPER = new ObjectMapper();

  protected final TokenRecord record;
  protected final DatevHttpClient http;
  protected final Environment env;

  protected DatevServiceBase(TokenRecord record, String oauthClientId, HttpLogHook logHook) {
    if (record == null || record.getAccessToken() == null || record.getAccessToken().isBlank()) {
      throw new IllegalArgumentException("access_token required");
    }
    this.record = record;
    this.env = record.getEnvironment();
    this.http = new DatevHttpClient(oauthClientId, record.getAccessToken(), logHook);
  }

  protected String host(String key) {
    return Catalog.platformHost(env, key);
  }

  public JsonNode listClients() throws IOException, InterruptedException {
    String url = host("clients") + "/clients";
    HttpResponse<byte[]> resp = http.get(url, false);
    String body = bodyString(resp);
    if (resp.statusCode() >= 400) {
      throw new IllegalStateException("list clients failed: HTTP " + resp.statusCode() + " " + body);
    }
    return MAPPER.readTree(body.isBlank() ? "[]" : body);
  }

  protected static String bodyString(HttpResponse<byte[]> resp) {
    byte[] b = resp.body();
    if (b == null || b.length == 0) {
      return "";
    }
    return new String(b, StandardCharsets.UTF_8);
  }

  protected static String header(HttpResponse<?> resp, String name) {
    return resp.headers().firstValue(name).orElse(null);
  }
}
