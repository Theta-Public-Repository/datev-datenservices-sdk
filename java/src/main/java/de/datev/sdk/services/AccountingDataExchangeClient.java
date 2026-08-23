package de.datev.sdk.services;

import com.fasterxml.jackson.databind.JsonNode;
import de.datev.sdk.TokenRecord;
import de.datev.sdk.http.HttpLogHook;
import java.io.IOException;
import java.net.http.HttpResponse;

/** Accounting Data Exchange — export jobs + clients. */
public final class AccountingDataExchangeClient extends DatevServiceBase {

  public AccountingDataExchangeClient(TokenRecord record, String oauthClientId) {
    this(record, oauthClientId, null);
  }

  public AccountingDataExchangeClient(
      TokenRecord record, String oauthClientId, HttpLogHook logHook) {
    super(record, oauthClientId, logHook);
  }

  public JsonNode startExport(String clientId, String jsonPayload)
      throws IOException, InterruptedException {
    String url = host("exchange") + "/clients/" + clientId + "/jobs";
    HttpResponse<byte[]> resp = http.postJson(url, jsonPayload);
    String body = bodyString(resp);
    int code = resp.statusCode();
    if (code != 200 && code != 201 && code != 202) {
      throw new IllegalStateException("export start failed: HTTP " + code + " " + body);
    }
    return MAPPER.readTree(body.isBlank() ? "{}" : body);
  }

  public JsonNode getJob(String clientId, String jobId)
      throws IOException, InterruptedException {
    String url = host("exchange") + "/clients/" + clientId + "/jobs/" + jobId;
    HttpResponse<byte[]> resp = http.get(url, true);
    String body = bodyString(resp);
    if (resp.statusCode() >= 400) {
      throw new IllegalStateException("export status failed: HTTP " + resp.statusCode() + " " + body);
    }
    return MAPPER.readTree(body.isBlank() ? "{}" : body);
  }
}
