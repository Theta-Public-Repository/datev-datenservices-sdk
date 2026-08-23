#include "datev/datev_c.h"

#include "datev/oauth_client.hpp"
#include "datev/pkce.hpp"
#include "datev/status.hpp"
#include "datev/token_store.hpp"

#include <cstdlib>
#include <cstring>
#include <ctime>
#include <memory>
#include <optional>
#include <string>

struct datev_oauth {
  std::unique_ptr<datev::OAuthPkceClient> client;
};

namespace {

thread_local std::string g_last_error = "";

void set_error(const std::string& msg) { g_last_error = msg; }

char* dup_cstr(const std::string& s) {
  char* p = static_cast<char*>(std::malloc(s.size() + 1));
  if (!p) return nullptr;
  std::memcpy(p, s.c_str(), s.size() + 1);
  return p;
}

}  // namespace

extern "C" {

DATEV_API const char* datev_last_error(void) {
  return g_last_error.empty() ? "" : g_last_error.c_str();
}

DATEV_API void datev_free(char* p) { std::free(p); }

DATEV_API datev_oauth* datev_oauth_create(const char* client_id,
                                          const char* client_secret,
                                          const char* redirect_uri,
                                          datev_environment env) {
  try {
    datev::OAuthClientConfig cfg;
    cfg.client_id = client_id ? client_id : "";
    cfg.client_secret = client_secret ? client_secret : "";
    cfg.redirect_uri = redirect_uri ? redirect_uri : "";
    cfg.environment =
        env == DATEV_ENV_PRODUCTION ? datev::EnvironmentKind::Production
                                    : datev::EnvironmentKind::Sandbox;
    auto store = std::make_shared<datev::InMemoryTokenStore>();
    auto* wrap = new datev_oauth;
    wrap->client = std::make_unique<datev::OAuthPkceClient>(std::move(cfg), store);
    set_error("");
    return wrap;
  } catch (const std::exception& ex) {
    set_error(ex.what());
    return nullptr;
  }
}

DATEV_API void datev_oauth_destroy(datev_oauth* client) { delete client; }

DATEV_API int datev_oauth_start_authorize(datev_oauth* client,
                                          const char* service_key,
                                          datev_token_kind kind,
                                          const char* bestand,
                                          char** out_url,
                                          char** out_state) {
  if (!client || !client->client || !out_url || !out_state) {
    set_error("invalid arguments");
    return -1;
  }
  try {
    std::optional<std::string> b;
    if (bestand && *bestand) b = bestand;
    auto token_kind =
        kind == DATEV_TOKEN_LONG ? datev::TokenKind::Long : datev::TokenKind::Short;
    auto [url, session] =
        client->client->start_authorize(service_key ? service_key : "", token_kind, b);
    *out_url = dup_cstr(url);
    *out_state = dup_cstr(session.state);
    if (!*out_url || !*out_state) {
      datev_free(*out_url);
      datev_free(*out_state);
      *out_url = *out_state = nullptr;
      set_error("out of memory");
      return -1;
    }
    set_error("");
    return 0;
  } catch (const std::exception& ex) {
    set_error(ex.what());
    return -1;
  }
}

DATEV_API int datev_oauth_complete_callback(datev_oauth* client,
                                            const char* code,
                                            const char* state) {
  if (!client || !client->client) {
    set_error("invalid client");
    return -1;
  }
  try {
    client->client->complete_callback(code ? code : "", state ? state : "");
    set_error("");
    return 0;
  } catch (const std::exception& ex) {
    set_error(ex.what());
    return -1;
  }
}

DATEV_API int datev_oauth_disconnect(datev_oauth* client, const char* service_key) {
  if (!client || !client->client) {
    set_error("invalid client");
    return -1;
  }
  try {
    client->client->disconnect(service_key ? service_key : "");
    set_error("");
    return 0;
  } catch (const std::exception& ex) {
    set_error(ex.what());
    return -1;
  }
}

DATEV_API datev_connection_status datev_derive_status(int has_refresh_token,
                                                      int access_confirmed,
                                                      long long refresh_expires_unix,
                                                      long long now_unix) {
  using namespace datev;
  std::optional<TimePoint> exp;
  if (refresh_expires_unix > 0) {
    exp = Clock::from_time_t(static_cast<std::time_t>(refresh_expires_unix));
  }
  std::optional<TimePoint> now;
  if (now_unix > 0) {
    now = Clock::from_time_t(static_cast<std::time_t>(now_unix));
  }
  auto s = derive_status(has_refresh_token != 0, exp, access_confirmed != 0, now);
  switch (s) {
    case ConnectionStatus::Connected:
      return DATEV_STATUS_CONNECTED;
    case ConnectionStatus::Expiring:
      return DATEV_STATUS_EXPIRING;
    default:
      return DATEV_STATUS_DISCONNECTED;
  }
}

DATEV_API char* datev_pkce_code_challenge(const char* verifier) {
  try {
    auto c = datev::Pkce::code_challenge_s256(verifier ? verifier : "");
    set_error("");
    return dup_cstr(c);
  } catch (const std::exception& ex) {
    set_error(ex.what());
    return nullptr;
  }
}

}  // extern "C"
