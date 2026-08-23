#include "datev/catalog.hpp"

#include <stdexcept>

namespace datev {

std::string Catalog::issuer(EnvironmentKind env) {
  return env == EnvironmentKind::Production ? "https://login.datev.de/openid"
                                            : "https://login.datev.de/openidsandbox";
}

std::unordered_map<std::string, std::string> Catalog::url_fallbacks(EnvironmentKind env) {
  if (env == EnvironmentKind::Production) {
    return {{"authorization", "https://login.datev.de/openid/authorize"},
            {"token", "https://api.datev.de/token"},
            {"revocation", "https://api.datev.de/revoke"},
            {"userinfo", "https://api.datev.de/userinfo"}};
  }
  return {{"authorization", "https://login.datev.de/openidsandbox/authorize"},
          {"token", "https://sandbox-api.datev.de/token"},
          {"revocation", "https://sandbox-api.datev.de/revoke"},
          {"userinfo", "https://sandbox-api.datev.de/userinfo"}};
}

std::string Catalog::platform_host(EnvironmentKind env, const std::string& key) {
  using M = std::unordered_map<std::string, std::string>;
  static const M prod = {
      {"clients", "https://accounting-clients.api.datev.de/platform/v2"},
      {"documents", "https://accounting-documents.api.datev.de/platform/v2"},
      {"extf", "https://accounting-extf-files.api.datev.de/platform/v3"},
      {"dxso", "https://accounting-dxso-jobs.api.datev.de/platform/v2"},
      {"exchange", "https://accounting-data-exchange.api.datev.de/platform/v1"},
  };
  static const M sandbox = {
      {"clients", "https://accounting-clients.api.datev.de/platform-sandbox/v2"},
      {"documents", "https://accounting-documents.api.datev.de/platform-sandbox/v2"},
      {"extf", "https://accounting-extf-files.api.datev.de/platform-sandbox/v3"},
      {"dxso", "https://accounting-dxso-jobs.api.datev.de/platform-sandbox/v2"},
      {"exchange", "https://accounting-data-exchange.api.datev.de/platform-sandbox/v1"},
  };
  const auto& map = env == EnvironmentKind::Production ? prod : sandbox;
  auto it = map.find(key);
  if (it == map.end()) throw std::invalid_argument("unknown platform host key: " + key);
  return it->second;
}

const std::unordered_map<std::string, ServiceDescriptor>& Catalog::services() {
  static const std::unordered_map<std::string, ServiceDescriptor> s = {
      {ServiceKeys::Buchungsdatenservice,
       {ServiceKeys::Buchungsdatenservice,
        "Buchungsdatenservice",
        {"datev:accounting:clients", "datev:accounting:extf-files"},
        "extf"}},
      {ServiceKeys::Belegbilderservice,
       {ServiceKeys::Belegbilderservice,
        "Belegbilderservice",
        {"datev:accounting:clients", "datev:accounting:documents"},
        "documents"}},
      {ServiceKeys::Rechnungsdatenservice,
       {ServiceKeys::Rechnungsdatenservice,
        "Rechnungsdatenservice 1.0",
        {"datev:accounting:clients", "datev:accounting:dxso-jobs"},
        "dxso"}},
      {ServiceKeys::AccountingDataExchange,
       {ServiceKeys::AccountingDataExchange,
        "Accounting Data Exchange",
        {"datev:accounting:clients", "datev:accounting:exchange"},
        "exchange"}},
  };
  return s;
}

const ServiceDescriptor& Catalog::require_service(const std::string& key) {
  const auto& map = services();
  auto it = map.find(key);
  if (it == map.end()) throw std::invalid_argument("unknown service: " + key);
  return it->second;
}

}  // namespace datev
