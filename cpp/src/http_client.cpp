#include "datev/http_client.hpp"

#include "datev/pkce.hpp"
#include "datev/status.hpp"

#include <sstream>
#include <stdexcept>

#if defined(_WIN32)
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#  include <winhttp.h>
#  pragma comment(lib, "winhttp.lib")
#else
#  include <curl/curl.h>
#endif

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

std::string form_encode(const std::unordered_map<std::string, std::string>& form) {
  std::ostringstream oss;
  bool first = true;
  for (const auto& kv : form) {
    if (!first) oss << '&';
    first = false;
    oss << url_encode(kv.first) << '=' << url_encode(kv.second);
  }
  return oss.str();
}

std::string to_lower(std::string s) {
  for (char& c : s)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  return s;
}

#if defined(_WIN32)

std::wstring widen(const std::string& utf8) {
  if (utf8.empty()) return L"";
  int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
  std::wstring w(static_cast<size_t>(n), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), &w[0], n);
  return w;
}

std::string narrow(const wchar_t* w, int len = -1) {
  if (!w) return {};
  int n = WideCharToMultiByte(CP_UTF8, 0, w, len, nullptr, 0, nullptr, nullptr);
  std::string s(static_cast<size_t>(n), '\0');
  WideCharToMultiByte(CP_UTF8, 0, w, len, &s[0], n, nullptr, nullptr);
  return s;
}

struct UrlParts {
  bool https = true;
  std::wstring host;
  INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT;
  std::wstring path_query;
};

UrlParts parse_url(const std::string& url) {
  URL_COMPONENTS uc{};
  uc.dwStructSize = sizeof(uc);
  wchar_t host[256]{};
  wchar_t path[2048]{};
  wchar_t extra[2048]{};
  uc.lpszHostName = host;
  uc.dwHostNameLength = 256;
  uc.lpszUrlPath = path;
  uc.dwUrlPathLength = 2048;
  uc.lpszExtraInfo = extra;
  uc.dwExtraInfoLength = 2048;
  auto wurl = widen(url);
  if (!WinHttpCrackUrl(wurl.c_str(), 0, 0, &uc)) {
    throw std::runtime_error("WinHttpCrackUrl failed for " + url);
  }
  UrlParts p;
  p.https = uc.nScheme == INTERNET_SCHEME_HTTPS;
  p.host.assign(host, uc.dwHostNameLength);
  p.port = uc.nPort;
  p.path_query.assign(path, uc.dwUrlPathLength);
  if (uc.dwExtraInfoLength) p.path_query.append(extra, uc.dwExtraInfoLength);
  return p;
}

HttpResponse winhttp_request(const std::string& method,
                             const std::string& url,
                             const std::string& body,
                             const std::string& content_type,
                             const std::unordered_map<std::string, std::string>& headers,
                             int timeout_seconds) {
  auto parts = parse_url(url);
  HINTERNET session = WinHttpOpen(L"datev-sdk/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                  WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session) throw std::runtime_error("WinHttpOpen failed");

  DWORD timeout_ms = static_cast<DWORD>(timeout_seconds) * 1000;
  WinHttpSetTimeouts(session, timeout_ms, timeout_ms, timeout_ms, timeout_ms);

  HINTERNET connect =
      WinHttpConnect(session, parts.host.c_str(), parts.port, 0);
  if (!connect) {
    WinHttpCloseHandle(session);
    throw std::runtime_error("WinHttpConnect failed");
  }

  DWORD flags = parts.https ? WINHTTP_FLAG_SECURE : 0;
  auto wmethod = widen(method);
  HINTERNET request =
      WinHttpOpenRequest(connect, wmethod.c_str(), parts.path_query.c_str(), nullptr,
                         WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
  if (!request) {
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    throw std::runtime_error("WinHttpOpenRequest failed");
  }

  std::wstring hdrs;
  if (!content_type.empty()) {
    hdrs += L"Content-Type: ";
    hdrs += widen(content_type);
    hdrs += L"\r\n";
  }
  for (const auto& kv : headers) {
    hdrs += widen(kv.first);
    hdrs += L": ";
    hdrs += widen(kv.second);
    hdrs += L"\r\n";
  }

  BOOL ok = WinHttpSendRequest(request, hdrs.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : hdrs.c_str(),
                               hdrs.empty() ? 0 : static_cast<DWORD>(-1L),
                               body.empty() ? WINHTTP_NO_REQUEST_DATA
                                            : const_cast<char*>(body.data()),
                               static_cast<DWORD>(body.size()), static_cast<DWORD>(body.size()), 0);
  if (!ok || !WinHttpReceiveResponse(request, nullptr)) {
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    throw std::runtime_error("WinHttp send/receive failed for " + url);
  }

  HttpResponse resp;
  DWORD status = 0;
  DWORD status_size = sizeof(status);
  WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                      WINHTTP_HEADER_NAME_BY_INDEX, &status, &status_size, WINHTTP_NO_HEADER_INDEX);
  resp.status = static_cast<int>(status);

  // Location
  DWORD loc_len = 0;
  WinHttpQueryHeaders(request, WINHTTP_QUERY_LOCATION, WINHTTP_HEADER_NAME_BY_INDEX, nullptr,
                      &loc_len, WINHTTP_NO_HEADER_INDEX);
  if (GetLastError() == ERROR_INSUFFICIENT_BUFFER && loc_len > 0) {
    std::wstring loc(loc_len / sizeof(wchar_t), L'\0');
    if (WinHttpQueryHeaders(request, WINHTTP_QUERY_LOCATION, WINHTTP_HEADER_NAME_BY_INDEX, &loc[0],
                            &loc_len, WINHTTP_NO_HEADER_INDEX)) {
      while (!loc.empty() && loc.back() == L'\0') loc.pop_back();
      resp.location = narrow(loc.c_str());
    }
  }

  // Raw headers for transaction id etc.
  DWORD raw_len = 0;
  WinHttpQueryHeaders(request, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX, nullptr,
                      &raw_len, WINHTTP_NO_HEADER_INDEX);
  if (GetLastError() == ERROR_INSUFFICIENT_BUFFER && raw_len > 0) {
    std::wstring raw(raw_len / sizeof(wchar_t), L'\0');
    if (WinHttpQueryHeaders(request, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX,
                            &raw[0], &raw_len, WINHTTP_NO_HEADER_INDEX)) {
      std::string hdr_text = narrow(raw.c_str());
      std::istringstream iss(hdr_text);
      std::string line;
      while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto pos = line.find(':');
        if (pos == std::string::npos) continue;
        auto key = to_lower(line.substr(0, pos));
        auto val = line.substr(pos + 1);
        while (!val.empty() && val.front() == ' ') val.erase(val.begin());
        resp.headers[key] = val;
      }
    }
  }

  std::string body_out;
  for (;;) {
    DWORD avail = 0;
    if (!WinHttpQueryDataAvailable(request, &avail)) break;
    if (avail == 0) break;
    std::string chunk(avail, '\0');
    DWORD read = 0;
    if (!WinHttpReadData(request, &chunk[0], avail, &read)) break;
    chunk.resize(read);
    body_out += chunk;
  }
  resp.body = std::move(body_out);

  WinHttpCloseHandle(request);
  WinHttpCloseHandle(connect);
  WinHttpCloseHandle(session);
  return resp;
}

#else  // libcurl

size_t write_cb(char* ptr, size_t size, size_t nmemb, void* userdata) {
  auto* out = static_cast<std::string*>(userdata);
  out->append(ptr, size * nmemb);
  return size * nmemb;
}

size_t header_cb(char* buffer, size_t size, size_t nitems, void* userdata) {
  auto* resp = static_cast<HttpResponse*>(userdata);
  size_t len = size * nitems;
  std::string line(buffer, len);
  while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) line.pop_back();
  auto pos = line.find(':');
  if (pos != std::string::npos) {
    auto key = to_lower(line.substr(0, pos));
    auto val = line.substr(pos + 1);
    while (!val.empty() && val.front() == ' ') val.erase(val.begin());
    resp->headers[key] = val;
    if (key == "location") resp->location = val;
  }
  return len;
}

HttpResponse curl_request(const std::string& method,
                          const std::string& url,
                          const std::string& body,
                          const std::string& content_type,
                          const std::unordered_map<std::string, std::string>& headers,
                          int timeout_seconds) {
  static bool inited = false;
  if (!inited) {
    curl_global_init(CURL_GLOBAL_DEFAULT);
    inited = true;
  }
  CURL* curl = curl_easy_init();
  if (!curl) throw std::runtime_error("curl_easy_init failed");

  HttpResponse resp;
  struct curl_slist* hdr = nullptr;
  if (!content_type.empty()) {
    hdr = curl_slist_append(hdr, ("Content-Type: " + content_type).c_str());
  }
  for (const auto& kv : headers) {
    hdr = curl_slist_append(hdr, (kv.first + ": " + kv.second).c_str());
  }

  curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
  curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method.c_str());
  curl_easy_setopt(curl, CURLOPT_HTTPHEADER, hdr);
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, &resp.body);
  curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, header_cb);
  curl_easy_setopt(curl, CURLOPT_HEADERDATA, &resp);
  curl_easy_setopt(curl, CURLOPT_TIMEOUT, static_cast<long>(timeout_seconds));
  if (!body.empty()) {
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.data());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(body.size()));
  }

  CURLcode rc = curl_easy_perform(curl);
  if (rc != CURLE_OK) {
    std::string err = curl_easy_strerror(rc);
    curl_slist_free_all(hdr);
    curl_easy_cleanup(curl);
    throw std::runtime_error(std::string("curl: ") + err);
  }
  long code = 0;
  curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
  resp.status = static_cast<int>(code);
  curl_slist_free_all(hdr);
  curl_easy_cleanup(curl);
  return resp;
}

#endif

}  // namespace

HttpClient::HttpClient(int timeout_seconds) : timeout_seconds_(timeout_seconds) {}
HttpClient::~HttpClient() = default;

HttpResponse HttpClient::request(const std::string& method,
                                 const std::string& url,
                                 const std::string& body,
                                 const std::string& content_type,
                                 const std::unordered_map<std::string, std::string>& headers) const {
#if defined(_WIN32)
  return winhttp_request(method, url, body, content_type, headers, timeout_seconds_);
#else
  return curl_request(method, url, body, content_type, headers, timeout_seconds_);
#endif
}

HttpResponse HttpClient::get(const std::string& url,
                             const std::unordered_map<std::string, std::string>& headers) const {
  return request("GET", url, {}, {}, headers);
}

HttpResponse HttpClient::post_form(const std::string& url,
                                   const std::unordered_map<std::string, std::string>& form,
                                   const std::unordered_map<std::string, std::string>& headers) const {
  return request("POST", url, form_encode(form), "application/x-www-form-urlencoded", headers);
}

HttpResponse HttpClient::post_bytes(const std::string& url,
                                    const std::vector<unsigned char>& body,
                                    const std::string& content_type,
                                    const std::unordered_map<std::string, std::string>& headers) const {
  std::string s(body.begin(), body.end());
  return request("POST", url, s, content_type, headers);
}

HttpResponse HttpClient::post_json(const std::string& url,
                                   const std::string& json_body,
                                   const std::unordered_map<std::string, std::string>& headers) const {
  return request("POST", url, json_body, "application/json", headers);
}

DatevHttpClient::DatevHttpClient(std::string oauth_client_id,
                                 std::string access_token,
                                 HttpLogHook log_hook)
    : oauth_client_id_(std::move(oauth_client_id)),
      access_token_(std::move(access_token)),
      log_hook_(std::move(log_hook)),
      http_(120) {}

HttpResponse DatevHttpClient::send(const std::string& method,
                                   const std::string& url,
                                   const std::string& body,
                                   const std::string& content_type,
                                   const std::unordered_map<std::string, std::string>& extra_headers,
                                   bool log_response_body) const {
  std::unordered_map<std::string, std::string> headers = extra_headers;
  headers["Authorization"] = "Bearer " + access_token_;
  headers["X-DATEV-Client-Id"] = oauth_client_id_;

  if (log_hook_) {
    HttpLogEntry e;
    e.timestamp = format_berlin(Clock::now());
    e.direction = "request";
    e.method = method;
    e.url = url;
    e.headers = Pkce::redact_headers({{"Authorization", "Bearer ***"},
                                      {"X-DATEV-Client-Id", oauth_client_id_}});
    log_hook_(e);
  }

  HttpResponse resp;
  if (method == "GET") {
    resp = http_.get(url, headers);
  } else if (method == "POST") {
    resp = http_.request("POST", url, body, content_type, headers);
  } else {
    resp = http_.request(method, url, body, content_type, headers);
  }

  if (log_hook_) {
    HttpLogEntry e;
    e.timestamp = format_berlin(Clock::now());
    e.direction = "response";
    e.method = method;
    e.url = url;
    e.status = resp.status;
    e.headers = Pkce::redact_headers(resp.headers);
    auto it = resp.headers.find("x-global-transaction-id");
    if (it != resp.headers.end()) e.transaction_id = it->second;
    if (log_response_body || resp.status >= 400) {
      e.body_preview = resp.body.size() <= 4000 ? resp.body : resp.body.substr(0, 4000);
    }
    log_hook_(e);
  }
  return resp;
}

}  // namespace datev
