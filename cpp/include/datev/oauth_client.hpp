#pragma once

#include "http_client.hpp"
#include "models.hpp"
#include "token_store.hpp"

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace datev {

struct DiscoveryDocument {
  std::string issuer;
  std::string authorization_endpoint;
  std::string token_endpoint;
  std::string revocation_endpoint;
  std::string userinfo_endpoint;
};

struct DisconnectResult {
  bool revoked = false;
  bool deleted = false;
  std::optional<std::string> error;
};

/// Build openid + profile + Fach scopes (+ offline_access + bestand for long RT).
std::vector<std::string> build_scopes(const std::string& service_key,
                                      TokenKind kind,
                                      const std::optional<std::string>& bestand = std::nullopt);

class OAuthPkceClient {
 public:
  OAuthPkceClient(OAuthClientConfig config, std::shared_ptr<ITokenStore> store);
  ~OAuthPkceClient() = default;

  DiscoveryDocument get_discovery();

  /// Returns (authorize_url, session). Open URL in browser; keep session via state.
  std::pair<std::string, AuthorizeSession> start_authorize(
      const std::string& service_key,
      TokenKind token_kind = TokenKind::Short,
      const std::optional<std::string>& bestand = std::nullopt);

  TokenRecord complete_callback(const std::string& code, const std::string& state);

  TokenRecord mark_short_connected(const std::string& service_key);

  TokenRecord confirm_access_rights(const std::string& service_key,
                                    const std::string& client_id,
                                    const std::string& clients_base_url);

  TokenRecord refresh(const std::string& service_key);

  DisconnectResult disconnect(const std::string& service_key);

  ITokenStore& store() { return *store_; }
  const OAuthClientConfig& config() const { return config_; }

 private:
  void revoke_raw(const DiscoveryDocument& disc, const std::string& refresh_token);
  std::pair<std::optional<std::string>, std::optional<std::string>> userinfo(
      const DiscoveryDocument& disc, const std::string& access_token);

  OAuthClientConfig config_;
  std::shared_ptr<ITokenStore> store_;
  HttpClient http_;
  std::optional<DiscoveryDocument> discovery_;
  std::unordered_map<std::string, AuthorizeSession> sessions_;
};

}  // namespace datev
