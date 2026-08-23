/*
 * Connect sample — set DATEV_CLIENT_ID / DATEV_CLIENT_SECRET / DATEV_REDIRECT_URI
 * from the DATEV Developer Portal, then compile against the datev-sdk JAR.
 *
 * Not wired into the Maven main sources on purpose (keeps the library clean).
 * Example:
 *   mvn -q package
 *   javac -cp target/datev-sdk-0.1.0.jar examples/ConnectSample.java
 *   java  -cp target/datev-sdk-0.1.0.jar;examples ConnectSample
 *
 * (On Unix use : instead of ; in -cp.)
 */

import de.datev.sdk.Catalog;
import de.datev.sdk.Environment;
import de.datev.sdk.OAuthClientConfig;
import de.datev.sdk.StatusHelper;
import de.datev.sdk.TokenKind;
import de.datev.sdk.TokenRecord;
import de.datev.sdk.oauth.InMemoryTokenStore;
import de.datev.sdk.oauth.OAuthPkceClient;
import de.datev.sdk.services.BuchungsdatenserviceClient;
import com.sun.net.httpserver.HttpServer;
import java.net.InetSocketAddress;
import java.net.URI;
import java.net.URLDecoder;
import java.nio.charset.StandardCharsets;
import java.util.HashMap;
import java.util.Map;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.atomic.AtomicReference;

public final class ConnectSample {

  public static void main(String[] args) throws Exception {
    String clientId = env("DATEV_CLIENT_ID");
    String clientSecret = env("DATEV_CLIENT_SECRET");
    // Static redirect — must match the portal registration exactly.
    String redirect = env("DATEV_REDIRECT_URI");
    Environment environment =
        Environment.fromWire(System.getenv().getOrDefault("DATEV_ENVIRONMENT", "sandbox"));
    String service = System.getenv().getOrDefault("DATEV_SERVICE", "buchungsdatenservice");

    OAuthClientConfig config =
        new OAuthClientConfig(clientId, clientSecret, redirect, environment);

    try (OAuthPkceClient oauth = new OAuthPkceClient(config, new InMemoryTokenStore())) {
      // Short-lived first. Bestand is unknown here — list clients after connect
      // before requesting a long-lived token.
      OAuthPkceClient.AuthorizeStart start =
          oauth.startAuthorize(service, TokenKind.SHORT, null);
      System.out.println("Open in browser:\n" + start.url());
      System.out.println("Manage tokens at: " + Catalog.TOKREVUI_URL);

      URI redirectUri = URI.create(redirect);
      AtomicReference<String> codeRef = new AtomicReference<>();
      AtomicReference<String> stateRef = new AtomicReference<>();
      CountDownLatch latch = new CountDownLatch(1);

      int port = redirectUri.getPort() > 0 ? redirectUri.getPort() : 8765;
      HttpServer server = HttpServer.create(new InetSocketAddress(port), 0);
      server.createContext(
          redirectUri.getPath() == null || redirectUri.getPath().isBlank()
              ? "/"
              : redirectUri.getPath(),
          exchange -> {
            Map<String, String> q = query(exchange.getRequestURI().getRawQuery());
            codeRef.set(q.get("code"));
            stateRef.set(q.get("state"));
            byte[] ok = "OK — you can close this window.".getBytes(StandardCharsets.UTF_8);
            exchange.sendResponseHeaders(200, ok.length);
            exchange.getResponseBody().write(ok);
            exchange.close();
            latch.countDown();
          });
      server.start();

      latch.await();
      server.stop(0);

      TokenRecord record = oauth.completeCallback(codeRef.get(), stateRef.get());
      record = oauth.markShortConnected(service);

      System.out.println("Status: " + record.getStatus().wireValue());
      System.out.println(
          "Valid until: "
              + StatusHelper.formatBerlin(record.getRefreshExpiresAt())
              + " "
              + StatusHelper.humanizeRemaining(record.getRefreshExpiresAt()));
      System.out.println("Authorised by: " + record.getIssuedByName());

      BuchungsdatenserviceClient svc = new BuchungsdatenserviceClient(record, clientId);
      var clients = svc.listClients();
      System.out.println("Clients JSON: " + clients);
      System.out.println(
          "Pick a Bestand in your host app (from this list or settings), "
              + "then re-authorize with TokenKind.LONG + bestand if you need offline_access.");

      System.out.println("Disconnect: " + oauth.disconnect(service));
    }
  }

  private static String env(String name) {
    String v = System.getenv(name);
    if (v == null || v.isBlank()) {
      throw new IllegalStateException("Missing env " + name + " (from DATEV Developer Portal)");
    }
    return v;
  }

  private static Map<String, String> query(String raw) {
    Map<String, String> out = new HashMap<>();
    if (raw == null || raw.isBlank()) {
      return out;
    }
    for (String part : raw.split("&")) {
      int i = part.indexOf('=');
      if (i < 0) {
        out.put(URLDecoder.decode(part, StandardCharsets.UTF_8), "");
      } else {
        out.put(
            URLDecoder.decode(part.substring(0, i), StandardCharsets.UTF_8),
            URLDecoder.decode(part.substring(i + 1), StandardCharsets.UTF_8));
      }
    }
    return out;
  }
}
