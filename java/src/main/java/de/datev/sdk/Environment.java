package de.datev.sdk;

/** Sandbox vs. production endpoints. */
public enum Environment {
  PRODUCTION("production"),
  SANDBOX("sandbox");

  private final String wire;

  Environment(String wire) {
    this.wire = wire;
  }

  public String wireValue() {
    return wire;
  }

  public static Environment fromWire(String value) {
    if (value == null || value.isBlank()) {
      return SANDBOX;
    }
    String v = value.trim().toLowerCase();
    if ("production".equals(v)) {
      return PRODUCTION;
    }
    if ("sandbox".equals(v)) {
      return SANDBOX;
    }
    throw new IllegalArgumentException("unknown environment: " + value);
  }
}
