#include "datev/models.hpp"

#include <stdexcept>

namespace datev {

void validate_static_redirect_uri(const std::string& uri) {
  std::string u = uri;
  // trim
  while (!u.empty() && (u.front() == ' ' || u.front() == '\t')) u.erase(u.begin());
  while (!u.empty() && (u.back() == ' ' || u.back() == '\t')) u.pop_back();

  if (u.empty())
    throw std::invalid_argument("redirect_uri is required and must be static");

  auto starts = [&](const char* p) {
    return u.size() >= std::char_traits<char>::length(p) &&
           u.compare(0, std::char_traits<char>::length(p), p) == 0;
  };
  // case-insensitive https / http prefixes — keep simple ASCII lower
  auto lower_prefix = [](std::string s, size_t n) {
    for (size_t i = 0; i < n && i < s.size(); ++i) {
      if (s[i] >= 'A' && s[i] <= 'Z') s[i] = static_cast<char>(s[i] - 'A' + 'a');
    }
    return s;
  };
  std::string low = lower_prefix(u, 16);
  bool ok = low.compare(0, 8, "https://") == 0 || low.compare(0, 16, "http://localhost") == 0 ||
            low.compare(0, 16, "http://127.0.0.1") == 0;
  if (!ok) {
    throw std::invalid_argument(
        "redirect_uri must be an absolute http(s) URI matching the DATEV Developer Portal "
        "registration");
  }
  for (const char* bad : {"{", "}", "<", ">", "${"}) {
    if (u.find(bad) != std::string::npos) {
      throw std::invalid_argument(
          "redirect_uri must be static — do not embed templates or dynamic segments");
    }
  }
  (void)starts;
}

void OAuthClientConfig::ensure_valid() const { validate_static_redirect_uri(redirect_uri); }

}  // namespace datev
