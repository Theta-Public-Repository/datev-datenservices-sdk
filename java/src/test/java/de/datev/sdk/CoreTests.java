package de.datev.sdk;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import de.datev.sdk.oauth.InMemoryTokenStore;
import de.datev.sdk.oauth.OAuthPkceClient;
import de.datev.sdk.oauth.Pkce;
import java.time.Instant;
import java.time.temporal.ChronoUnit;
import java.util.Map;
import org.junit.jupiter.api.Test;

class CoreTests {

  @Test
  void pkceLengthsMeetDatevMinimum() {
    String v = Pkce.generateCodeVerifier(64);
    assertTrue(v.length() >= 43 && v.length() <= 128);
    assertTrue(Pkce.codeChallengeS256(v).length() >= 40);
    assertTrue(Pkce.generateState().length() >= 20);
    assertTrue(Pkce.generateNonce().length() >= 20);
  }

  @Test
  void redactRemovesAuthorization() {
    Map<String, String> h =
        Pkce.redactHeaders(
            Map.of(
                "Authorization", "Bearer secret-token",
                "X-DATEV-Client-Id", "abc"));
    assertEquals("[REDACTED]", h.get("Authorization"));
    assertEquals("abc", h.get("X-DATEV-Client-Id"));
  }

  @Test
  void deriveStatusBoundaries() {
    Instant now = Instant.parse("2026-07-29T12:00:00Z");
    assertEquals(
        ConnectionStatus.DISCONNECTED, StatusHelper.deriveStatus(false, null, true, now));
    assertEquals(
        ConnectionStatus.DISCONNECTED, StatusHelper.deriveStatus(true, null, false, now));
    assertEquals(
        ConnectionStatus.CONNECTED,
        StatusHelper.deriveStatus(true, now.plus(10, ChronoUnit.DAYS), true, now));
    assertEquals(
        ConnectionStatus.EXPIRING,
        StatusHelper.deriveStatus(true, now.plus(6, ChronoUnit.HOURS), true, now));
    assertEquals(
        ConnectionStatus.DISCONNECTED,
        StatusHelper.deriveStatus(true, now.minus(1, ChronoUnit.MINUTES), true, now));
  }

  @Test
  void formatBerlinExact() {
    // 2026-03-14 08:42 UTC = 09:42 Europe/Berlin (CET, before DST)
    Instant dt = Instant.parse("2026-03-14T08:42:00Z");
    assertEquals("14.03.2026 09:42", StatusHelper.formatBerlin(dt));
  }

  @Test
  void humanizeRemainingShowsHours() {
    Instant now = Instant.parse("2026-01-01T00:00:00Z");
    Instant later = now.plus(6, ChronoUnit.HOURS).plus(12, ChronoUnit.MINUTES);
    assertTrue(StatusHelper.humanizeRemaining(later, now).contains("6 h"));
  }

  @Test
  void redirectUriMustBeStatic() {
    RedirectUriRules.validateStatic("http://localhost:8765/callback");
    new OAuthClientConfig("id", "secret", "http://localhost:8765/callback");
    IllegalArgumentException ex =
        assertThrows(
            IllegalArgumentException.class,
            () ->
                new OAuthClientConfig(
                    "id", "secret", "https://app.example/{tenant}/cb"));
    assertTrue(ex.getMessage().toLowerCase().contains("static"));
  }

  @Test
  void buildScopesLongRequiresBestand() {
    assertThrows(
        IllegalArgumentException.class,
        () -> OAuthPkceClient.buildScopes("buchungsdatenservice", TokenKind.LONG, null));
    var scopes =
        OAuthPkceClient.buildScopes("buchungsdatenservice", TokenKind.LONG, "12345-67890");
    assertTrue(scopes.contains("offline_access"));
    assertTrue(scopes.contains("datev:iam:client:12345-67890"));
  }

  @Test
  void disconnectDeletesEvenWithoutToken() throws Exception {
    InMemoryTokenStore store = new InMemoryTokenStore();
    try (OAuthPkceClient oauth =
        new OAuthPkceClient(
            new OAuthClientConfig("id", "secret", "http://localhost/callback"), store)) {
      OAuthPkceClient.DisconnectResult result = oauth.disconnect("buchungsdatenservice");
      assertTrue(result.deleted());
    }
  }
}
