package de.datev.sdk.http;

@FunctionalInterface
public interface HttpLogHook {
  void accept(HttpLogEntry entry);
}
