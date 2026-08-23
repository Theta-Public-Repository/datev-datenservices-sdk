#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <vector>

namespace datev {

enum class EnvironmentKind { Production, Sandbox };

enum class TokenKind { Short, Long };

enum class ConnectionStatus { Connected, Expiring, Disconnected };

/// Official service keys (match DATEV product naming / C# & Python SDKs).
namespace ServiceKeys {
inline constexpr const char* Buchungsdatenservice = "buchungsdatenservice";
inline constexpr const char* Belegbilderservice = "belegbilderservice";
inline constexpr const char* Rechnungsdatenservice = "rechnungsdatenservice";
inline constexpr const char* AccountingDataExchange = "accounting-data-exchange";
}  // namespace ServiceKeys

using Clock = std::chrono::system_clock;
using TimePoint = Clock::time_point;

struct TokenRecord {
  std::string service_key;
  EnvironmentKind environment = EnvironmentKind::Sandbox;
  TokenKind token_kind = TokenKind::Short;
  std::optional<std::string> access_token;
  std::optional<std::string> refresh_token;
  std::optional<TimePoint> access_expires_at;
  std::optional<TimePoint> refresh_expires_at;
  std::vector<std::string> scopes;
  std::optional<std::string> issued_by_name;
  std::optional<std::string> issued_by_email;
  std::optional<std::string> bestand;
  std::optional<TimePoint> access_confirmed_at;
  ConnectionStatus status = ConnectionStatus::Disconnected;
};

struct OAuthClientConfig {
  std::string client_id;
  std::string client_secret;
  std::string redirect_uri;  // MUST be static, portal-registered
  EnvironmentKind environment = EnvironmentKind::Sandbox;

  void ensure_valid() const;
};

/// Reject empty, relative, or template-looking redirect URIs.
void validate_static_redirect_uri(const std::string& uri);

struct AuthorizeSession {
  std::string service_key;
  std::string code_verifier;
  std::string state;
  std::string nonce;
  std::vector<std::string> scopes;
  TokenKind token_kind = TokenKind::Short;
  std::optional<std::string> bestand;
};

inline const char* to_string(ConnectionStatus s) {
  switch (s) {
    case ConnectionStatus::Connected:
      return "connected";
    case ConnectionStatus::Expiring:
      return "expiring";
    case ConnectionStatus::Disconnected:
    default:
      return "disconnected";
  }
}

inline const char* to_string(EnvironmentKind e) {
  return e == EnvironmentKind::Production ? "production" : "sandbox";
}

inline const char* to_string(TokenKind t) {
  return t == TokenKind::Long ? "long" : "short";
}

}  // namespace datev
