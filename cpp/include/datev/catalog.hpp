#pragma once

#include "models.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace datev {

struct ServiceDescriptor {
  std::string key;
  std::string display_name;
  std::vector<std::string> fach_scopes;
  std::string platform_host_key;  // clients | documents | extf | dxso | exchange
};

struct Catalog {
  static constexpr const char* TokRevUiUrl = "https://apps.datev.de/tokrevui";
  static constexpr int ExpiringThresholdSeconds = 24 * 60 * 60;

  static std::string issuer(EnvironmentKind env);
  static std::unordered_map<std::string, std::string> url_fallbacks(EnvironmentKind env);
  static std::string platform_host(EnvironmentKind env, const std::string& key);
  static const std::unordered_map<std::string, ServiceDescriptor>& services();
  static const ServiceDescriptor& require_service(const std::string& key);
};

}  // namespace datev
