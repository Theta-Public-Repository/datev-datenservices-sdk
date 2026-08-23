package de.datev.sdk;

import java.time.Duration;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/** Issuers, URL fallbacks, platform hosts, service descriptors. */
public final class Catalog {

  public static final String TOKREVUI_URL = "https://apps.datev.de/tokrevui";
  public static final Duration EXPIRING_THRESHOLD = Duration.ofHours(24);

  private static final Map<String, ServiceDescriptor> SERVICES;

  static {
    Map<String, ServiceDescriptor> m = new LinkedHashMap<>();
    m.put(
        DatevServiceKeys.BUCHUNGSDATENSERVICE,
        new ServiceDescriptor(
            DatevServiceKeys.BUCHUNGSDATENSERVICE,
            "Buchungsdatenservice",
            List.of("datev:accounting:clients", "datev:accounting:extf-files"),
            "extf"));
    m.put(
        DatevServiceKeys.BELEGBILDERSERVICE,
        new ServiceDescriptor(
            DatevServiceKeys.BELEGBILDERSERVICE,
            "Belegbilderservice",
            List.of("datev:accounting:clients", "datev:accounting:documents"),
            "documents"));
    m.put(
        DatevServiceKeys.RECHNUNGSDATENSERVICE,
        new ServiceDescriptor(
            DatevServiceKeys.RECHNUNGSDATENSERVICE,
            "Rechnungsdatenservice 1.0",
            List.of("datev:accounting:clients", "datev:accounting:dxso-jobs"),
            "dxso"));
    m.put(
        DatevServiceKeys.ACCOUNTING_DATA_EXCHANGE,
        new ServiceDescriptor(
            DatevServiceKeys.ACCOUNTING_DATA_EXCHANGE,
            "Accounting Data Exchange",
            List.of("datev:accounting:clients", "datev:accounting:exchange"),
            "exchange"));
    SERVICES = Collections.unmodifiableMap(m);
  }

  private Catalog() {}

  public static String issuer(Environment env) {
    return env == Environment.PRODUCTION
        ? "https://login.datev.de/openid"
        : "https://login.datev.de/openidsandbox";
  }

  public static Map<String, String> urlFallbacks(Environment env) {
    if (env == Environment.PRODUCTION) {
      return Map.of(
          "authorization", "https://login.datev.de/openid/authorize",
          "token", "https://api.datev.de/token",
          "revocation", "https://api.datev.de/revoke",
          "userinfo", "https://api.datev.de/userinfo");
    }
    return Map.of(
        "authorization", "https://login.datev.de/openidsandbox/authorize",
        "token", "https://sandbox-api.datev.de/token",
        "revocation", "https://sandbox-api.datev.de/revoke",
        "userinfo", "https://sandbox-api.datev.de/userinfo");
  }

  public static String platformHost(Environment env, String key) {
    Map<String, String> map =
        env == Environment.PRODUCTION
            ? Map.of(
                "clients", "https://accounting-clients.api.datev.de/platform/v2",
                "documents", "https://accounting-documents.api.datev.de/platform/v2",
                "extf", "https://accounting-extf-files.api.datev.de/platform/v3",
                "dxso", "https://accounting-dxso-jobs.api.datev.de/platform/v2",
                "exchange", "https://accounting-data-exchange.api.datev.de/platform/v1")
            : Map.of(
                "clients", "https://accounting-clients.api.datev.de/platform-sandbox/v2",
                "documents", "https://accounting-documents.api.datev.de/platform-sandbox/v2",
                "extf", "https://accounting-extf-files.api.datev.de/platform-sandbox/v3",
                "dxso", "https://accounting-dxso-jobs.api.datev.de/platform-sandbox/v2",
                "exchange", "https://accounting-data-exchange.api.datev.de/platform-sandbox/v1");
    String host = map.get(key);
    if (host == null) {
      throw new IllegalArgumentException("unknown platform host key: " + key);
    }
    return host;
  }

  public static Map<String, ServiceDescriptor> services() {
    return SERVICES;
  }

  public static ServiceDescriptor requireService(String serviceKey) {
    ServiceDescriptor d = SERVICES.get(serviceKey);
    if (d == null) {
      throw new IllegalArgumentException("unknown service: " + serviceKey);
    }
    return d;
  }
}
