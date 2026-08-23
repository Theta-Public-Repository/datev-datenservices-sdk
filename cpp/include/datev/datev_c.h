#ifndef DATEV_C_H
#define DATEV_C_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

#if defined(_WIN32) && defined(DATEV_SDK_SHARED)
#  ifdef DATEV_SDK_EXPORTS
#    define DATEV_API __declspec(dllexport)
#  else
#    define DATEV_API __declspec(dllimport)
#  endif
#else
#  define DATEV_API
#endif

typedef struct datev_oauth datev_oauth;

/** 0 = sandbox, 1 = production */
typedef enum datev_environment {
  DATEV_ENV_SANDBOX = 0,
  DATEV_ENV_PRODUCTION = 1
} datev_environment;

/** 0 = short-lived, 1 = long-lived (needs bestand) */
typedef enum datev_token_kind {
  DATEV_TOKEN_SHORT = 0,
  DATEV_TOKEN_LONG = 1
} datev_token_kind;

typedef enum datev_connection_status {
  DATEV_STATUS_DISCONNECTED = 0,
  DATEV_STATUS_CONNECTED = 1,
  DATEV_STATUS_EXPIRING = 2
} datev_connection_status;

/**
 * Create OAuth PKCE client with in-memory token store.
 * redirect_uri must be the exact static URI from the DATEV Developer Portal.
 * Returns NULL on invalid config; check datev_last_error().
 */
DATEV_API datev_oauth* datev_oauth_create(const char* client_id,
                                          const char* client_secret,
                                          const char* redirect_uri,
                                          datev_environment env);

DATEV_API void datev_oauth_destroy(datev_oauth* client);

/**
 * Build authorize URL. Caller frees *out_url and *out_state with datev_free().
 * service_key e.g. "buchungsdatenservice"
 * bestand may be NULL for short tokens; required for long.
 */
DATEV_API int datev_oauth_start_authorize(datev_oauth* client,
                                          const char* service_key,
                                          datev_token_kind kind,
                                          const char* bestand,
                                          char** out_url,
                                          char** out_state);

/** Exchange code+state for tokens. Returns 0 on success. */
DATEV_API int datev_oauth_complete_callback(datev_oauth* client,
                                            const char* code,
                                            const char* state);

/** Revoke (best effort) + delete local token. */
DATEV_API int datev_oauth_disconnect(datev_oauth* client, const char* service_key);

DATEV_API datev_connection_status datev_derive_status(int has_refresh_token,
                                                     int access_confirmed,
                                                     long long refresh_expires_unix,
                                                     long long now_unix);

DATEV_API char* datev_pkce_code_challenge(const char* verifier);

DATEV_API void datev_free(char* p);

/** Thread-local last error message (English). Never NULL. */
DATEV_API const char* datev_last_error(void);

#ifdef __cplusplus
}
#endif

#endif /* DATEV_C_H */
