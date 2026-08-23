package de.datev.sdk.services;

import com.fasterxml.jackson.databind.JsonNode;
import de.datev.sdk.TokenRecord;
import de.datev.sdk.http.HttpLogHook;
import java.io.IOException;
import java.net.http.HttpResponse;
import java.util.LinkedHashMap;
import java.util.Map;

/** Buchungsdatenservice — EXTF import + job poll + clients. */
public final class BuchungsdatenserviceClient extends DatevServiceBase {

  public BuchungsdatenserviceClient(TokenRecord record, String oauthClientId) {
    this(record, oauthClientId, null);
  }

  public BuchungsdatenserviceClient(TokenRecord record, String oauthClientId, HttpLogHook logHook) {
    super(record, oauthClientId, logHook);
  }

  public Map<String, String> importExtf(String clientId, String filename, byte[] content)
      throws IOException, InterruptedException {
    if (filename == null
        || !filename.startsWith("EXTF_")
        || !filename.endsWith(".csv")) {
      throw new IllegalArgumentException("filename must match EXTF_*.csv");
    }
    String url = host("extf") + "/clients/" + clientId + "/extf-files/import";
    Map<String, String> extra = new LinkedHashMap<>();
    extra.put("Filename", filename);
    HttpResponse<byte[]> resp = http.postBytes(url, content, "application/octet-stream", extra);
    String body = bodyString(resp);
    int code = resp.statusCode();
    if (code != 200 && code != 202) {
      throw new IllegalStateException("EXTF import failed: HTTP " + code + " " + body);
    }
    Map<String, String> out = new LinkedHashMap<>();
    out.put("status", String.valueOf(code));
    out.put("location", header(resp, "Location"));
    out.put("transaction_id", header(resp, "X-Global-Transaction-ID"));
    return out;
  }

  public JsonNode getExtfJob(String clientId, String jobId)
      throws IOException, InterruptedException {
    String url = host("extf") + "/clients/" + clientId + "/extf-files/jobs/" + jobId;
    HttpResponse<byte[]> resp = http.get(url, true);
    String body = bodyString(resp);
    if (resp.statusCode() >= 400) {
      throw new IllegalStateException("EXTF job failed: HTTP " + resp.statusCode() + " " + body);
    }
    return MAPPER.readTree(body.isBlank() ? "{}" : body);
  }
}
