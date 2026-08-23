#include "datev/token_store.hpp"

namespace datev {

std::optional<TokenRecord> InMemoryTokenStore::get(const std::string& service_key) const {
  auto it = data_.find(service_key);
  if (it == data_.end()) return std::nullopt;
  return it->second;
}

void InMemoryTokenStore::save(const TokenRecord& record) { data_[record.service_key] = record; }

void InMemoryTokenStore::remove(const std::string& service_key) { data_.erase(service_key); }

}  // namespace datev
