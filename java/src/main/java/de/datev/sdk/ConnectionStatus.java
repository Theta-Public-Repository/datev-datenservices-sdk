package de.datev.sdk;

/** Ampel: verbunden / läuft bald ab / getrennt. */
public enum ConnectionStatus {
  CONNECTED("connected"),
  EXPIRING("expiring"),
  DISCONNECTED("disconnected");

  private final String wire;

  ConnectionStatus(String wire) {
    this.wire = wire;
  }

  public String wireValue() {
    return wire;
  }
}
