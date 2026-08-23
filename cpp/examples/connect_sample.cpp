// Minimal connect sample — prints the authorize URL, then waits for code+state on stdin.
// Set DATEV_CLIENT_ID / DATEV_CLIENT_SECRET / DATEV_REDIRECT_URI (or edit below).

#include "datev/datev.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

static const char* env_or(const char* key, const char* fallback) {
  const char* v = std::getenv(key);
  return (v && *v) ? v : fallback;
}

int main() {
  using namespace datev;

  OAuthClientConfig cfg;
  cfg.client_id = env_or("DATEV_CLIENT_ID", "YOUR_CLIENT_ID");
  cfg.client_secret = env_or("DATEV_CLIENT_SECRET", "YOUR_CLIENT_SECRET");
  cfg.redirect_uri = env_or("DATEV_REDIRECT_URI", "http://localhost:8765/callback");
  cfg.environment = EnvironmentKind::Sandbox;

  try {
    cfg.ensure_valid();
  } catch (const std::exception& ex) {
    std::cerr << "Config error: " << ex.what() << "\n";
    return 1;
  }

  auto store = std::make_shared<InMemoryTokenStore>();
  OAuthPkceClient oauth(cfg, store);

  auto [url, session] = oauth.start_authorize(ServiceKeys::Buchungsdatenservice);
  std::cout << "Open this URL in a browser:\n\n" << url << "\n\n";
  std::cout << "After redirect, paste ?code=...&state=... values.\n";
  std::cout << "Expected state: " << session.state << "\n";
  std::cout << "code: ";
  std::string code;
  std::getline(std::cin, code);
  std::cout << "state: ";
  std::string state;
  std::getline(std::cin, state);

  if (code.empty()) {
    std::cout << "(No code entered — exiting without token exchange.)\n";
    return 0;
  }

  try {
    auto record = oauth.complete_callback(code, state);
    std::cout << "Got access token for " << record.service_key << "\n";
    if (record.issued_by_name) std::cout << "User: " << *record.issued_by_name << "\n";
  } catch (const std::exception& ex) {
    std::cerr << "Token exchange failed: " << ex.what() << "\n";
    return 1;
  }
  return 0;
}
