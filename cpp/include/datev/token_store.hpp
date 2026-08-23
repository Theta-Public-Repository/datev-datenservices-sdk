#pragma once

#include "models.hpp"

#include <optional>
#include <string>
#include <unordered_map>

namespace datev {

class ITokenStore {
 public:
  virtual ~ITokenStore() = default;
  virtual std::optional<TokenRecord> get(const std::string& service_key) const = 0;
  virtual void save(const TokenRecord& record) = 0;
  virtual void remove(const std::string& service_key) = 0;
};

/// Simple process-lifetime store. Swap for encrypted DB / OS keychain in production.
class InMemoryTokenStore : public ITokenStore {
 public:
  std::optional<TokenRecord> get(const std::string& service_key) const override;
  void save(const TokenRecord& record) override;
  void remove(const std::string& service_key) override;

 private:
  std::unordered_map<std::string, TokenRecord> data_;
};

}  // namespace datev
