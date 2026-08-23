#pragma once

#include "http_client.hpp"
#include "models.hpp"

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace datev {

/// Shared base: list clients + authenticated HTTP.
class DatevServiceBase {
 public:
  DatevServiceBase(TokenRecord record, std::string oauth_client_id, HttpLogHook log_hook = nullptr);
  virtual ~DatevServiceBase() = default;

  /// GET .../clients — JSON body as string (parse in your app).
  std::string list_clients();

 protected:
  std::string host(const std::string& key) const;
  HttpResponse send(const std::string& method,
                    const std::string& url,
                    const std::string& body = {},
                    const std::string& content_type = {},
                    const std::unordered_map<std::string, std::string>& extra = {},
                    bool log_body = false) const;

  TokenRecord record_;
  EnvironmentKind env_;
  DatevHttpClient http_;
};

struct ImportResult {
  int status = 0;
  std::optional<std::string> location;
  std::optional<std::string> transaction_id;
  std::string body;
};

class BuchungsdatenserviceClient : public DatevServiceBase {
 public:
  using DatevServiceBase::DatevServiceBase;

  /// POST EXTF import. filename must match EXTF_*.csv
  ImportResult import_extf(const std::string& client_id,
                           const std::string& filename,
                           const std::vector<unsigned char>& content);

  std::string get_extf_job(const std::string& client_id, const std::string& job_id);
};

class BelegbilderserviceClient : public DatevServiceBase {
 public:
  using DatevServiceBase::DatevServiceBase;

  std::string upload_document(const std::string& client_id,
                              const std::string& filename,
                              const std::vector<unsigned char>& content,
                              const std::string& content_type = "application/pdf");
};

class RechnungsdatenserviceClient : public DatevServiceBase {
 public:
  using DatevServiceBase::DatevServiceBase;

  std::string create_dxso_job(const std::string& client_id, const std::string& json_payload);
  std::string get_dxso_job(const std::string& client_id, const std::string& job_id);
};

class AccountingDataExchangeClient : public DatevServiceBase {
 public:
  using DatevServiceBase::DatevServiceBase;

  std::string start_export(const std::string& client_id, const std::string& json_payload);
  std::string get_job(const std::string& client_id, const std::string& job_id);
};

}  // namespace datev
