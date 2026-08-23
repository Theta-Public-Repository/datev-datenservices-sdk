#pragma once

#include <string>
#include <unordered_map>

namespace datev {

/// PKCE + OAuth helpers (DATEV: state/nonce ≥ 20 chars, verifier 43–128).
namespace Pkce {
constexpr int MinStateNonceLength = 20;

std::string generate_code_verifier(int length = 64);
std::string code_challenge_s256(const std::string& verifier);
std::string generate_state();
std::string generate_nonce();
std::string basic_auth_header(const std::string& client_id, const std::string& client_secret);
std::string base64_url(const unsigned char* data, size_t len);

/// Copy headers with Authorization replaced by [REDACTED].
std::unordered_map<std::string, std::string> redact_headers(
    const std::unordered_map<std::string, std::string>& headers);
}  // namespace Pkce

}  // namespace datev
