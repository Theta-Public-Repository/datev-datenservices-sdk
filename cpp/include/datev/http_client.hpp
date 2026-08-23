#pragma once

#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace datev {

struct HttpResponse {
  int status = 0;
  std::string body;
  std::unordered_map<std::string, std::string> headers;  // lower-case keys
  std::optional<std::string> location;
};

struct HttpLogEntry {
  std::string timestamp;
  std::string direction;  // request | response
  std::string method;
  std::string url;
  std::optional<int> status;
  std::unordered_map<std::string, std::string> headers;
  std::optional<std::string> body_preview;
  std::optional<std::string> transaction_id;
};

using HttpLogHook = std::function<void(const HttpLogEntry&)>;

/// Thin HTTP wrapper: WinHTTP on Windows, libcurl elsewhere.
class HttpClient {
 public:
  explicit HttpClient(int timeout_seconds = 60);
  ~HttpClient();

  HttpClient(const HttpClient&) = delete;
  HttpClient& operator=(const HttpClient&) = delete;

  HttpResponse get(const std::string& url,
                   const std::unordered_map<std::string, std::string>& headers = {}) const;

  HttpResponse post_form(const std::string& url,
                         const std::unordered_map<std::string, std::string>& form,
                         const std::unordered_map<std::string, std::string>& headers = {}) const;

  HttpResponse post_bytes(const std::string& url,
                          const std::vector<unsigned char>& body,
                          const std::string& content_type,
                          const std::unordered_map<std::string, std::string>& headers = {}) const;

  HttpResponse post_json(const std::string& url,
                         const std::string& json_body,
                         const std::unordered_map<std::string, std::string>& headers = {}) const;

  HttpResponse request(const std::string& method,
                       const std::string& url,
                       const std::string& body,
                       const std::string& content_type,
                       const std::unordered_map<std::string, std::string>& headers) const;

 private:
  int timeout_seconds_;
};

/// DATEV API calls with Bearer + X-DATEV-Client-Id.
class DatevHttpClient {
 public:
  DatevHttpClient(std::string oauth_client_id,
                  std::string access_token,
                  HttpLogHook log_hook = nullptr);

  HttpResponse send(const std::string& method,
                    const std::string& url,
                    const std::string& body = {},
                    const std::string& content_type = {},
                    const std::unordered_map<std::string, std::string>& extra_headers = {},
                    bool log_response_body = false) const;

 private:
  std::string oauth_client_id_;
  std::string access_token_;
  HttpLogHook log_hook_;
  HttpClient http_;
};

}  // namespace datev
