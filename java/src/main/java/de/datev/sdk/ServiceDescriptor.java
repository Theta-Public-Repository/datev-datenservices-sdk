package de.datev.sdk;

import java.util.List;

/** Catalog entry for one DATEV Datenservice. */
public record ServiceDescriptor(
    String key,
    String displayName,
    List<String> fachScopes,
    String platformHostKey
) {}
