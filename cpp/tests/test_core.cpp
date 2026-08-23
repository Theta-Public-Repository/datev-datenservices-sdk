#include "datev/datev.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

#define ASSERT_TRUE(cond)                                                                          \
  do {                                                                                             \
    if (!(cond)) {                                                                                 \
      std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " << #cond << "\n";              \
      std::exit(1);                                                                                \
    }                                                                                              \
  } while (0)

#define ASSERT_EQ(a, b)                                                                            \
  do {                                                                                             \
    auto _a = (a);                                                                                 \
    auto _b = (b);                                                                                 \
    if (!(_a == _b)) {                                                                             \
      std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " << #a << " == " << #b << "\n"; \
      std::exit(1);                                                                                \
    }                                                                                              \
  } while (0)

using namespace datev;
using namespace std::chrono;

static void test_pkce_lengths() {
  auto v = Pkce::generate_code_verifier(64);
  ASSERT_TRUE(v.size() >= 43 && v.size() <= 128);
  ASSERT_TRUE(Pkce::code_challenge_s256(v).size() >= 40);
  ASSERT_TRUE(Pkce::generate_state().size() >= 20);
  ASSERT_TRUE(Pkce::generate_nonce().size() >= 20);
}

static void test_redact() {
  auto h = Pkce::redact_headers(
      {{"Authorization", "Bearer secret"}, {"X-DATEV-Client-Id", "abc"}});
  ASSERT_EQ(h["Authorization"], std::string("[REDACTED]"));
  ASSERT_EQ(h["X-DATEV-Client-Id"], std::string("abc"));
}

static void test_derive_status() {
  const auto now = system_clock::from_time_t(1785326400);  // 2026-07-29 12:00:00 UTC
  ASSERT_EQ(derive_status(false, std::nullopt, true, now), ConnectionStatus::Disconnected);
  ASSERT_EQ(derive_status(true, std::nullopt, false, now), ConnectionStatus::Disconnected);
  ASSERT_EQ(derive_status(true, now + hours(24 * 10), true, now), ConnectionStatus::Connected);
  ASSERT_EQ(derive_status(true, now + hours(6), true, now), ConnectionStatus::Expiring);
  ASSERT_EQ(derive_status(true, now - minutes(1), true, now), ConnectionStatus::Disconnected);
}

static void test_format_berlin() {
  // 2026-03-14 08:42 UTC = 09:42 Europe/Berlin (still CET)
  const auto dt = system_clock::from_time_t(1773477720);
  ASSERT_EQ(format_berlin(dt), std::string("14.03.2026 09:42"));
}

static void test_humanize() {
  const auto now = system_clock::from_time_t(1767225600);  // 2026-01-01 UTC
  auto later = now + hours(6) + minutes(12);
  auto s = humanize_remaining(later, now);
  ASSERT_TRUE(s.find("6 h") != std::string::npos);
}

static void test_redirect_uri() {
  validate_static_redirect_uri("http://localhost:8765/callback");
  bool threw = false;
  try {
    validate_static_redirect_uri("https://app.example/{tenant}/cb");
  } catch (const std::invalid_argument&) {
    threw = true;
  }
  ASSERT_TRUE(threw);
}

static void test_disconnect_without_token() {
  auto store = std::make_shared<InMemoryTokenStore>();
  OAuthClientConfig cfg;
  cfg.client_id = "id";
  cfg.client_secret = "secret";
  cfg.redirect_uri = "http://localhost/callback";
  OAuthPkceClient oauth(cfg, store);
  auto r = oauth.disconnect(ServiceKeys::Buchungsdatenservice);
  ASSERT_TRUE(r.deleted);
}

static void test_build_scopes_short() {
  auto scopes = build_scopes(ServiceKeys::Buchungsdatenservice, TokenKind::Short);
  ASSERT_TRUE(std::find(scopes.begin(), scopes.end(), "openid") != scopes.end());
  ASSERT_TRUE(std::find(scopes.begin(), scopes.end(), "datev:accounting:extf-files") !=
              scopes.end());
}

static void test_catalog_hosts() {
  auto sandbox = Catalog::platform_host(EnvironmentKind::Sandbox, "extf");
  ASSERT_TRUE(sandbox.find("platform-sandbox") != std::string::npos);
  auto prod = Catalog::issuer(EnvironmentKind::Production);
  ASSERT_EQ(prod, std::string("https://login.datev.de/openid"));
}

int main() {
  test_pkce_lengths();
  test_redact();
  test_derive_status();
  test_format_berlin();
  test_humanize();
  test_redirect_uri();
  test_disconnect_without_token();
  test_build_scopes_short();
  test_catalog_hosts();
  std::cout << "All datev_sdk tests passed.\n";
  return 0;
}
