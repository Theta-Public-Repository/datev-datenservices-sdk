package de.datev.sdk.http;

import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;

/** One tech-log line (headers already redacted by the client). */
public final class HttpLogEntry {

  private final String timestamp;
  private final String direction;
  private final String method;
  private final String url;
  private final Integer status;
  private final Map<String, String> headers;
  private final String bodyPreview;
  private final String transactionId;

  public HttpLogEntry(
      String timestamp,
      String direction,
      String method,
      String url,
      Integer status,
      Map<String, String> headers,
      String bodyPreview,
      String transactionId) {
    this.timestamp = timestamp;
    this.direction = direction;
    this.method = method;
    this.url = url;
    this.status = status;
    this.headers =
        headers == null
            ? Map.of()
            : Collections.unmodifiableMap(new LinkedHashMap<>(headers));
    this.bodyPreview = bodyPreview;
    this.transactionId = transactionId;
  }

  public String timestamp() {
    return timestamp;
  }

  public String direction() {
    return direction;
  }

  public String method() {
    return method;
  }

  public String url() {
    return url;
  }

  public Integer status() {
    return status;
  }

  public Map<String, String> headers() {
    return headers;
  }

  public String bodyPreview() {
    return bodyPreview;
  }

  public String transactionId() {
    return transactionId;
  }
}
