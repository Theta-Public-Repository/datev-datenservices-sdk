package de.datev.sdk.services;

import com.fasterxml.jackson.databind.JsonNode;
import de.datev.sdk.TokenRecord;
import de.datev.sdk.http.HttpLogHook;
import java.io.IOException;
import java.net.http.HttpResponse;

/** Rechnungsdatenservice 1.0 — DXSO jobs + clients. */
public final class RechnungsdatenserviceClient extends DatevServiceBase {

  public RechnungsdatenserviceClient(TokenRecord record, String oauthClientId) {
    this(record, oauthClientId, null);
  }

  public RechnungsdatenserviceClient(
      TokenRecord record, String oauthClientId, HttpLogHook logHook) {
    super(record, oauthClientId, logHook);
  }

  public JsonNode createDxsoJob(String clientId, String jsonPayload)
      throws IOException, InterruptedException {
    String url = host("dxso") + "/clients/" + clientId + "/dxso-jobs";
    HttpResponse<byte[]> resp = http.postJson(url, jsonPayload);
    String body = bodyString(resp);
    int code = resp.statusCode();
    if (code != 200 && code != 201 && code != 202) {
      throw new IllegalStateException("DXSO create failed: HTTP " + code + " " + body);
    }
    return MAPPER.readTree(body.isBlank() ? "{}" : body);
  }

  public JsonNode getDxsoJob(String clientId, String jobId)
      throws IOException, InterruptedException {
    String url = host("dxso") + "/clients/" + clientId + "/dxso-jobs/" + jobId;
    HttpResponse<byte[]> resp = http.get(url, true);
    String body = bodyString(resp);
    if (resp.statusCode() >= 400) {
      throw new IllegalStateException("DXSO status failed: HTTP " + resp.statusCode() + " " + body);
    }
    return MAPPER.readTree(body.isBlank() ? "{}" : body);
  }
}
