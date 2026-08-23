#include "datev/services.hpp"

#include "datev/catalog.hpp"

#include <stdexcept>

namespace datev {

DatevServiceBase::DatevServiceBase(TokenRecord record,
                                   std::string oauth_client_id,
                                   HttpLogHook log_hook)
    : record_(std::move(record)),
      env_(record_.environment),
      http_(std::move(oauth_client_id),
            record_.access_token.value_or(""),
            std::move(log_hook)) {
  if (!record_.access_token || record_.access_token->empty())
    throw std::invalid_argument("access_token required");
}

std::string DatevServiceBase::host(const std::string& key) const {
  return Catalog::platform_host(env_, key);
}

HttpResponse DatevServiceBase::send(const std::string& method,
                                    const std::string& url,
                                    const std::string& body,
                                    const std::string& content_type,
                                    const std::unordered_map<std::string, std::string>& extra,
                                    bool log_body) const {
  return http_.send(method, url, body, content_type, extra, log_body);
}

std::string DatevServiceBase::list_clients() {
  auto url = host("clients") + "/clients";
  auto resp = send("GET", url, {}, {}, {}, true);
  if (resp.status >= 400)
    throw std::runtime_error("list clients failed: HTTP " + std::to_string(resp.status) + " " +
                             resp.body);
  return resp.body;
}

ImportResult BuchungsdatenserviceClient::import_extf(const std::string& client_id,
                                                     const std::string& filename,
                                                     const std::vector<unsigned char>& content) {
  if (filename.rfind("EXTF_", 0) != 0 ||
      filename.size() < 4 ||
      filename.compare(filename.size() - 4, 4, ".csv") != 0) {
    throw std::invalid_argument("filename must match EXTF_*.csv");
  }
  auto url = host("extf") + "/clients/" + client_id + "/extf-files/import";
  std::string body(content.begin(), content.end());
  auto resp = send("POST", url, body, "application/octet-stream", {{"Filename", filename}});
  if (resp.status != 200 && resp.status != 202) {
    throw std::runtime_error("EXTF import failed: HTTP " + std::to_string(resp.status) + " " +
                             resp.body);
  }
  ImportResult r;
  r.status = resp.status;
  r.location = resp.location;
  auto it = resp.headers.find("x-global-transaction-id");
  if (it != resp.headers.end()) r.transaction_id = it->second;
  r.body = resp.body;
  return r;
}

std::string BuchungsdatenserviceClient::get_extf_job(const std::string& client_id,
                                                     const std::string& job_id) {
  auto url = host("extf") + "/clients/" + client_id + "/extf-files/jobs/" + job_id;
  auto resp = send("GET", url, {}, {}, {}, true);
  if (resp.status >= 400)
    throw std::runtime_error("EXTF job failed: HTTP " + std::to_string(resp.status) + " " +
                             resp.body);
  return resp.body;
}

std::string BelegbilderserviceClient::upload_document(const std::string& client_id,
                                                      const std::string& filename,
                                                      const std::vector<unsigned char>& content,
                                                      const std::string& content_type) {
  auto url = host("documents") + "/clients/" + client_id + "/documents";
  std::string body(content.begin(), content.end());
  auto resp = send("POST", url, body, content_type, {{"Filename", filename}});
  if (resp.status != 200 && resp.status != 201) {
    throw std::runtime_error("upload failed: HTTP " + std::to_string(resp.status) + " " +
                             resp.body);
  }
  return resp.body;
}

std::string RechnungsdatenserviceClient::create_dxso_job(const std::string& client_id,
                                                         const std::string& json_payload) {
  auto url = host("dxso") + "/clients/" + client_id + "/dxso-jobs";
  auto resp = send("POST", url, json_payload, "application/json");
  if (resp.status != 200 && resp.status != 201 && resp.status != 202) {
    throw std::runtime_error("DXSO create failed: HTTP " + std::to_string(resp.status) + " " +
                             resp.body);
  }
  return resp.body;
}

std::string RechnungsdatenserviceClient::get_dxso_job(const std::string& client_id,
                                                      const std::string& job_id) {
  auto url = host("dxso") + "/clients/" + client_id + "/dxso-jobs/" + job_id;
  auto resp = send("GET", url, {}, {}, {}, true);
  if (resp.status >= 400)
    throw std::runtime_error("DXSO status failed: HTTP " + std::to_string(resp.status) + " " +
                             resp.body);
  return resp.body;
}

std::string AccountingDataExchangeClient::start_export(const std::string& client_id,
                                                       const std::string& json_payload) {
  auto url = host("exchange") + "/clients/" + client_id + "/jobs";
  auto resp = send("POST", url, json_payload, "application/json");
  if (resp.status != 200 && resp.status != 201 && resp.status != 202) {
    throw std::runtime_error("export start failed: HTTP " + std::to_string(resp.status) + " " +
                             resp.body);
  }
  return resp.body;
}

std::string AccountingDataExchangeClient::get_job(const std::string& client_id,
                                                  const std::string& job_id) {
  auto url = host("exchange") + "/clients/" + client_id + "/jobs/" + job_id;
  auto resp = send("GET", url, {}, {}, {}, true);
  if (resp.status >= 400)
    throw std::runtime_error("export status failed: HTTP " + std::to_string(resp.status) + " " +
                             resp.body);
  return resp.body;
}

}  // namespace datev
