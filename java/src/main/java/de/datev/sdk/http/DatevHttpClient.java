package de.datev.sdk.http;

import de.datev.sdk.oauth.Pkce;
import java.io.IOException;
import java.net.URI;
import java.net.URLEncoder;
import java.net.http.HttpClient;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;
import java.nio.charset.StandardCharsets;
import java.time.Duration;
import java.time.ZoneId;
import java.time.ZonedDateTime;
import java.time.format.DateTimeFormatter;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.Optional;

/** HTTP helper with Bearer + X-DATEV-Client-Id and redacted log hook. */
public final class DatevHttpClient {

  private static final ZoneId BERLIN = ZoneId.of("Europe/Berlin");
  private static final DateTimeFormatter TS = DateTimeFormatter.ofPattern("HH:mm:ss");

  private final String oauthClientId;
  private final String accessToken;
  private final HttpClient http;
  private final HttpLogHook logHook;

  public DatevHttpClient(String oauthClientId, String accessToken) {
    this(oauthClientId, accessToken, null, null);
  }

  public DatevHttpClient(String oauthClientId, String accessToken, HttpLogHook logHook) {
    this(oauthClientId, accessToken, null, logHook);
  }

  public DatevHttpClient(
      String oauthClientId, String accessToken, HttpClient http, HttpLogHook logHook) {
    this.oauthClientId = oauthClientId;
    this.accessToken = accessToken;
    this.http =
        http != null
            ? http
            : HttpClient.newBuilder().connectTimeout(Duration.ofSeconds(30)).build();
    this.logHook = logHook;
  }

  private static String ts() {
    return ZonedDateTime.now(BERLIN).format(TS);
  }

  private void emit(HttpLogEntry entry) {
    if (logHook == null) {
      return;
    }
    try {
      logHook.accept(entry);
    } catch (Exception ignored) {
      // never break the call because of logging
    }
  }

  public HttpResponse<byte[]> request(
      String method,
      String url,
      Map<String, String> extraHeaders,
      byte[] body,
      String contentType,
      Map<String, String> queryParams,
      boolean logResponseBody)
      throws IOException, InterruptedException {

    String fullUrl = appendQuery(url, queryParams);
    Map<String, String> hdrs = new LinkedHashMap<>();
    hdrs.put("Authorization", "Bearer " + accessToken);
    hdrs.put("X-DATEV-Client-Id", oauthClientId);
    if (extraHeaders != null) {
      hdrs.putAll(extraHeaders);
    }

    emit(
        new HttpLogEntry(
            ts(),
            "request",
            method,
            fullUrl,
            null,
            Pkce.redactHeaders(hdrs),
            bodyPreview(body),
            null));

    HttpRequest.Builder builder =
        HttpRequest.newBuilder(URI.create(fullUrl)).timeout(Duration.ofMinutes(2));
    for (Map.Entry<String, String> h : hdrs.entrySet()) {
      builder.header(h.getKey(), h.getValue());
    }

    HttpRequest.BodyPublisher publisher =
        body == null
            ? HttpRequest.BodyPublishers.noBody()
            : HttpRequest.BodyPublishers.ofByteArray(body);
    if (contentType != null && !contentType.isBlank() && body != null) {
      builder.header("Content-Type", contentType);
    }
    builder.method(method.toUpperCase(), publisher);

    HttpResponse<byte[]> resp = http.send(builder.build(), HttpResponse.BodyHandlers.ofByteArray());

    Map<String, String> rh = flattenHeaders(resp);
    String tx =
        firstHeader(resp, "X-Global-Transaction-ID")
            .or(() -> firstHeader(resp, "x-global-transaction-id"))
            .orElse(null);
    String bodyPrev = null;
    if (logResponseBody || resp.statusCode() >= 400) {
      String text = new String(resp.body() == null ? new byte[0] : resp.body(), StandardCharsets.UTF_8);
      bodyPrev = text.length() <= 4000 ? text : text.substring(0, 4000);
    }
    emit(
        new HttpLogEntry(
            ts(),
            "response",
            method,
            fullUrl,
            resp.statusCode(),
            Pkce.redactHeaders(rh),
            bodyPrev,
            tx));
    return resp;
  }

  public HttpResponse<byte[]> get(String url, boolean logResponseBody)
      throws IOException, InterruptedException {
    return request("GET", url, null, null, null, null, logResponseBody);
  }

  public HttpResponse<byte[]> postBytes(
      String url, byte[] body, String contentType, Map<String, String> extraHeaders)
      throws IOException, InterruptedException {
    return request("POST", url, extraHeaders, body, contentType, null, false);
  }

  public HttpResponse<byte[]> postJson(String url, String json)
      throws IOException, InterruptedException {
    byte[] bytes = json == null ? new byte[0] : json.getBytes(StandardCharsets.UTF_8);
    return request("POST", url, null, bytes, "application/json; charset=utf-8", null, false);
  }

  private static String bodyPreview(byte[] body) {
    if (body == null || body.length == 0) {
      return null;
    }
    if (body.length > 2048) {
      return null;
    }
    return new String(body, StandardCharsets.UTF_8);
  }

  private static String appendQuery(String url, Map<String, String> queryParams) {
    if (queryParams == null || queryParams.isEmpty()) {
      return url;
    }
    StringBuilder sb = new StringBuilder(url);
    sb.append(url.contains("?") ? '&' : '?');
    boolean first = true;
    for (Map.Entry<String, String> e : queryParams.entrySet()) {
      if (!first) {
        sb.append('&');
      }
      first = false;
      sb.append(URLEncoder.encode(e.getKey(), StandardCharsets.UTF_8));
      sb.append('=');
      sb.append(URLEncoder.encode(e.getValue() == null ? "" : e.getValue(), StandardCharsets.UTF_8));
    }
    return sb.toString();
  }

  private static Map<String, String> flattenHeaders(HttpResponse<?> resp) {
    Map<String, String> out = new LinkedHashMap<>();
    resp.headers()
        .map()
        .forEach(
            (k, values) -> {
              if (values != null && !values.isEmpty()) {
                out.put(k, String.join(",", values));
              }
            });
    return out;
  }

  private static Optional<String> firstHeader(HttpResponse<?> resp, String name) {
    return resp.headers().firstValue(name);
  }
}
