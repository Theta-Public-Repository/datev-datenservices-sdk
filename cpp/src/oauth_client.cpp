#include "datev/oauth_client.hpp"

#include "datev/catalog.hpp"
#include "datev/pkce.hpp"
#include "datev/status.hpp"

#include <sstream>
#include <stdexcept>

namespace datev {
namespace {

std::string url_encode(const std::string& s) {
  std::ostringstream oss;
  static const char* hex = "0123456789ABCDEF";
  for (unsigned char c : s) {
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' ||
        c == '_' || c == '.' || c == '~') {
      oss << static_cast<char>(c);
    } else {
      oss << '%' << hex[c >> 4] << hex[c & 15];
    }
  }
  return oss.str();
}

/// Tiny JSON string/number extractor — enough for OAuth token + userinfo payloads.
std::optional<std::string> json_string(const std::string& json, const std::string& key) {
  const std::string pat = "\"" + key + "\"";
  size_t pos = json.find(pat);
  if (pos == std::string::npos) return std::nullopt;
  pos = json.find(':', pos + pat.size());
  if (pos == std::string::npos) return std::nullopt;
  ++pos;
  while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\n' ||
                               json[pos] == '\r'))
    ++pos;
  if (pos >= json.size()) return std::nullopt;
  if (json[pos] == 'n') return std::nullopt;  // null
  if (json[pos] != '"') return std::nullopt;
  ++pos;
  std::string out;
  while (pos < json.size()) {
    char c = json[pos++];
    if (c == '\\' && pos < json.size()) {
      char n = json[pos++];
      if (n == '"' || n == '\\' || n == '/')
        out.push_back(n);
      else if (n == 'n')
        out.push_back('\n');
      else if (n == 't')
        out.push_back('\t');
      else
        out.push_back(n);
      continue;
    }
    if (c == '"') break;
    out.push_back(c);
  }
  return out;
}

std::optional<int> json_int(const std::string& json, const std::string& key) {
  const std::string pat = "\"" + key + "\"";
  size_t pos = json.find(pat);
  if (pos == std::string::npos) return std::nullopt;
  pos = json.find(':', pos + pat.size());
  if (pos == std::string::npos) return std::nullopt;
  ++pos;
  while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t')) ++pos;
  try {
    size_t end = 0;
    int v = std::stoi(json.substr(pos), &end);
    return v;
  } catch (...) {
    return std::nullopt;
  }
}

}  // namespace

std::vector<std::string> build_scopes(const std::string& service_key,
                                      TokenKind kind,
                                      const std::optional<std::string>& bestand) {
  const auto& desc = Catalog::require_service(service_key);
  std::vector<std::string> scopes = {"openid", "profile"};
  scopes.insert(scopes.end(), desc.fach_scopes.begin(), desc.fach_scopes.end());
  if (kind == TokenKind::Long) {
    if (!bestand || bestand->empty()) {
      throw std::invalid_argument(
          "bestand required for long-lived tokens — obtain it from GET /clients "
          "or your host app settings after the customer is known");
    }
    scopes.push_back("offline_access");
    scopes.push_back("datev:iam:client:" + *bestand);
  }
  // unique preserve order
  std::vector<std::string> out;
  for (const auto& s : scopes) {
    bool seen = false;
    for (const auto& o : out)
      if (o == s) {
        seen = true;
        break;
      }
    if (!seen) out.push_back(s);
  }
  return out;
}

OAuthPkceClient::OAuthPkceClient(OAuthClientConfig config, std::shared_ptr<ITokenStore> store)
    : config_(std::move(config)), store_(std::move(store)), http_(60) {
  config_.ensure_valid();
  if (!store_) throw std::invalid_argument("token store required");
}

DiscoveryDocument OAuthPkceClient::get_discovery() {
  if (discovery_) return *discovery_;
  const auto issuer = Catalog::issuer(config_.environment);
  const auto fb = Catalog::url_fallbacks(config_.environment);
  try {
    auto resp = http_.get(issuer + "/.well-known/openid-configuration");
    if (resp.status >= 400) throw std::runtime_error("discovery HTTP error");
    DiscoveryDocument d;
    d.issuer = json_string(resp.body, "issuer").value_or(issuer);
    d.authorization_endpoint =
        json_string(resp.body, "authorization_endpoint").value_or(fb.at("authorization"));
    d.token_endpoint = json_string(resp.body, "token_endpoint").value_or(fb.at("token"));
    d.revocation_endpoint =
        json_string(resp.body, "revocation_endpoint").value_or(fb.at("revocation"));
    d.userinfo_endpoint = json_string(resp.body, "userinfo_endpoint").value_or(fb.at("userinfo"));
    discovery_ = d;
  } catch (...) {
    discovery_ = DiscoveryDocument{issuer, fb.at("authorization"), fb.at("token"),
                                   fb.at("revocation"), fb.at("userinfo")};
  }
  return *discovery_;
}

std::pair<std::string, AuthorizeSession> OAuthPkceClient::start_authorize(
    const std::string& service_key,
    TokenKind token_kind,
    const std::optional<std::string>& bestand) {
  auto disc = get_discovery();
  AuthorizeSession session;
  session.service_key = service_key;
  session.code_verifier = Pkce::generate_code_verifier();
  session.state = Pkce::generate_state();
  session.nonce = Pkce::generate_nonce();
  session.scopes = build_scopes(service_key, token_kind, bestand);
  session.token_kind = token_kind;
  session.bestand = bestand;

  std::string scope_joined;
  for (size_t i = 0; i < session.scopes.size(); ++i) {
    if (i) scope_joined += ' ';
    scope_joined += session.scopes[i];
  }
  const auto challenge = Pkce::code_challenge_s256(session.code_verifier);

  std::ostringstream q;
  q << "client_id=" << url_encode(config_.client_id)
    << "&response_type=code"
    << "&redirect_uri=" << url_encode(config_.redirect_uri)
    << "&scope=" << url_encode(scope_joined)
    << "&state=" << url_encode(session.state)
    << "&nonce=" << url_encode(session.nonce)
    << "&code_challenge=" << url_encode(challenge)
    << "&code_challenge_method=S256"
    << "&enableWindowsSso=true";

  sessions_[session.state] = session;
  return {disc.authorization_endpoint + "?" + q.str(), session};
}

TokenRecord OAuthPkceClient::complete_callback(const std::string& code, const std::string& state) {
  auto it = sessions_.find(state);
  if (it == sessions_.end()) throw std::runtime_error("unknown or expired OAuth state");
  AuthorizeSession session = it->second;
  sessions_.erase(it);

  auto disc = get_discovery();
  auto existing = store_->get(session.service_key);
  if (existing && existing->refresh_token) {
    try {
      revoke_raw(disc, *existing->refresh_token);
    } catch (...) {
      /* best effort */
    }
  }

  auto resp = http_.post_form(
      disc.token_endpoint,
      {{"grant_type", "authorization_code"},
       {"code", code},
       {"redirect_uri", config_.redirect_uri},
       {"code_verifier", session.code_verifier}},
      {{"Authorization", Pkce::basic_auth_header(config_.client_id, config_.client_secret)}});

  if (resp.status >= 400) {
    throw std::runtime_error("token exchange failed: HTTP " + std::to_string(resp.status) + " " +
                             resp.body);
  }

  const auto now = Clock::now();
  auto at = json_string(resp.body, "access_token");
  std::optional<std::string> name, email;
  if (at && !at->empty()) {
    auto ui = userinfo(disc, *at);
    name = ui.first;
    email = ui.second;
  }

  TokenRecord record;
  record.service_key = session.service_key;
  record.environment = config_.environment;
  record.token_kind = session.token_kind;
  record.access_token = at;
  record.refresh_token = json_string(resp.body, "refresh_token");
  if (auto ei = json_int(resp.body, "expires_in")) {
    record.access_expires_at = now + std::chrono::seconds(*ei);
  } else {
    record.access_expires_at = now + std::chrono::hours(1);
  }
  if (auto rei = json_int(resp.body, "refresh_token_expires_in")) {
    record.refresh_expires_at = now + std::chrono::seconds(*rei);
  }
  record.scopes = session.scopes;
  record.issued_by_name = name;
  record.issued_by_email = email;
  record.bestand = session.bestand;
  record.status = ConnectionStatus::Disconnected;
  store_->save(record);
  return record;
}

TokenRecord OAuthPkceClient::mark_short_connected(const std::string& service_key) {
  auto record = store_->get(service_key);
  if (!record) throw std::runtime_error("no token");
  record->access_confirmed_at = Clock::now();
  record->status = derive_status(record->refresh_token.has_value(), record->refresh_expires_at, true);
  store_->save(*record);
  return *record;
}

TokenRecord OAuthPkceClient::confirm_access_rights(const std::string& service_key,
                                                   const std::string& client_id,
                                                   const std::string& clients_base_url) {
  auto record = store_->get(service_key);
  if (!record || !record->access_token) throw std::runtime_error("no token");

  std::string base = clients_base_url;
  while (!base.empty() && base.back() == '/') base.pop_back();
  std::string url = base + "/clients/" + client_id;

  DatevHttpClient api(config_.client_id, *record->access_token);
  auto resp = api.send("GET", url);
  if (resp.status >= 400) {
    record->status = ConnectionStatus::Disconnected;
    record->access_confirmed_at = std::nullopt;
    store_->save(*record);
    throw std::runtime_error("rights check failed: HTTP " + std::to_string(resp.status));
  }
  record->access_confirmed_at = Clock::now();
  record->bestand = client_id;
  record->status =
      derive_status(record->refresh_token.has_value(), record->refresh_expires_at, true);
  store_->save(*record);
  return *record;
}

TokenRecord OAuthPkceClient::refresh(const std::string& service_key) {
  auto record = store_->get(service_key);
  if (!record || !record->refresh_token) throw std::runtime_error("no refresh token");
  auto disc = get_discovery();
  auto resp = http_.post_form(
      disc.token_endpoint,
      {{"grant_type", "refresh_token"}, {"refresh_token", *record->refresh_token}},
      {{"Authorization", Pkce::basic_auth_header(config_.client_id, config_.client_secret)}});
  if (resp.status >= 400) {
    throw std::runtime_error("refresh failed: HTTP " + std::to_string(resp.status) + " " +
                             resp.body);
  }
  const auto now = Clock::now();
  if (auto at = json_string(resp.body, "access_token")) record->access_token = at;
  if (auto rt = json_string(resp.body, "refresh_token")) record->refresh_token = rt;
  if (auto ei = json_int(resp.body, "expires_in"))
    record->access_expires_at = now + std::chrono::seconds(*ei);
  if (auto rei = json_int(resp.body, "refresh_token_expires_in"))
    record->refresh_expires_at = now + std::chrono::seconds(*rei);
  record->status = derive_status(record->refresh_token.has_value(), record->refresh_expires_at,
                                 record->access_confirmed_at.has_value());
  store_->save(*record);
  return *record;
}

DisconnectResult OAuthPkceClient::disconnect(const std::string& service_key) {
  DisconnectResult result;
  auto record = store_->get(service_key);
  if (!record) {
    result.deleted = true;
    return result;
  }
  auto disc = get_discovery();
  if (record->refresh_token) {
    try {
      revoke_raw(disc, *record->refresh_token);
      result.revoked = true;
    } catch (const std::exception& ex) {
      result.error = ex.what();
    }
  }
  store_->remove(service_key);
  result.deleted = true;
  return result;
}

void OAuthPkceClient::revoke_raw(const DiscoveryDocument& disc, const std::string& refresh_token) {
  auto resp = http_.post_form(
      disc.revocation_endpoint,
      {{"token", refresh_token}, {"token_type_hint", "refresh_token"}},
      {{"Authorization", Pkce::basic_auth_header(config_.client_id, config_.client_secret)}});
  if (resp.status >= 300) {
    throw std::runtime_error("revoke failed: HTTP " + std::to_string(resp.status));
  }
}

std::pair<std::optional<std::string>, std::optional<std::string>> OAuthPkceClient::userinfo(
    const DiscoveryDocument& disc, const std::string& access_token) {
  auto resp =
      http_.get(disc.userinfo_endpoint, {{"Authorization", "Bearer " + access_token}});
  if (resp.status >= 400) return {std::nullopt, std::nullopt};
  return {json_string(resp.body, "name"), json_string(resp.body, "email")};
}

}  // namespace datev
