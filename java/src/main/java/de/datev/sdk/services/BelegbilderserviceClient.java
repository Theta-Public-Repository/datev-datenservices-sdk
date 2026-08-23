package de.datev.sdk.services;

import com.fasterxml.jackson.databind.JsonNode;
import de.datev.sdk.TokenRecord;
import de.datev.sdk.http.HttpLogHook;
import java.io.IOException;
import java.net.http.HttpResponse;
import java.util.LinkedHashMap;
import java.util.Map;

/** Belegbilderservice — document upload + clients. */
public final class BelegbilderserviceClient extends DatevServiceBase {

  public BelegbilderserviceClient(TokenRecord record, String oauthClientId) {
    this(record, oauthClientId, null);
  }

  public BelegbilderserviceClient(TokenRecord record, String oauthClientId, HttpLogHook logHook) {
    super(record, oauthClientId, logHook);
  }

  public JsonNode uploadDocument(String clientId, String filename, byte[] content)
      throws IOException, InterruptedException {
    return uploadDocument(clientId, filename, content, "application/pdf");
  }

  public JsonNode uploadDocument(
      String clientId, String filename, byte[] content, String contentType)
      throws IOException, InterruptedException {
    String url = host("documents") + "/clients/" + clientId + "/documents";
    Map<String, String> extra = new LinkedHashMap<>();
    extra.put("Filename", filename);
    HttpResponse<byte[]> resp = http.postBytes(url, content, contentType, extra);
    String body = bodyString(resp);
    int code = resp.statusCode();
    if (code != 200 && code != 201) {
      throw new IllegalStateException("upload failed: HTTP " + code + " " + body);
    }
    if (body.isBlank()) {
      return MAPPER.createObjectNode();
    }
    return MAPPER.readTree(body);
  }
}
