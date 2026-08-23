package de.datev.sdk;

/**
 * Rejects empty, relative, or obviously dynamic redirect URIs.
 * Must match the DATEV Developer Portal registration exactly.
 */
public final class RedirectUriRules {

  private RedirectUriRules() {}

  public static void validateStatic(String uri) {
    String u = uri == null ? "" : uri.trim();
    if (u.isEmpty()) {
      throw new IllegalArgumentException("redirect_uri is required and must be static");
    }
    boolean ok =
        startsIgnoreCase(u, "https://")
            || startsIgnoreCase(u, "http://localhost")
            || startsIgnoreCase(u, "http://127.0.0.1");
    if (!ok) {
      throw new IllegalArgumentException(
          "redirect_uri must be an absolute http(s) URI matching the DATEV Developer Portal registration");
    }
    if (u.contains("{")
        || u.contains("}")
        || u.contains("<")
        || u.contains(">")
        || u.contains("${")) {
      throw new IllegalArgumentException(
          "redirect_uri must be static — do not embed templates or dynamic segments");
    }
  }

  private static boolean startsIgnoreCase(String value, String prefix) {
    return value.regionMatches(true, 0, prefix, 0, prefix.length());
  }
}
