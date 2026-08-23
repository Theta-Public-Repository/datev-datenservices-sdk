#include "datev/pkce.hpp"

#include <array>
#include <cctype>
#include <random>
#include <stdexcept>
#include <vector>

#if defined(_WIN32)
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#  include <bcrypt.h>
#  pragma comment(lib, "bcrypt.lib")
#else
#  include <fstream>
#endif

namespace datev {
namespace {

// Minimal SHA-256 (public-domain style) — avoids OpenSSL for PKCE-only builds.
class Sha256 {
 public:
  Sha256() { reset(); }

  void update(const unsigned char* data, size_t len) {
    for (size_t i = 0; i < len; ++i) {
      data_[datalen_++] = data[i];
      if (datalen_ == 64) {
        transform();
        bitlen_ += 512;
        datalen_ = 0;
      }
    }
  }

  void final(unsigned char hash[32]) {
    size_t i = datalen_;
    if (datalen_ < 56) {
      data_[i++] = 0x80;
      while (i < 56) data_[i++] = 0x00;
    } else {
      data_[i++] = 0x80;
      while (i < 64) data_[i++] = 0x00;
      transform();
      std::fill(data_.begin(), data_.begin() + 56, static_cast<unsigned char>(0));
    }
    bitlen_ += datalen_ * 8;
    data_[63] = static_cast<unsigned char>(bitlen_);
    data_[62] = static_cast<unsigned char>(bitlen_ >> 8);
    data_[61] = static_cast<unsigned char>(bitlen_ >> 16);
    data_[60] = static_cast<unsigned char>(bitlen_ >> 24);
    data_[59] = static_cast<unsigned char>(bitlen_ >> 32);
    data_[58] = static_cast<unsigned char>(bitlen_ >> 40);
    data_[57] = static_cast<unsigned char>(bitlen_ >> 48);
    data_[56] = static_cast<unsigned char>(bitlen_ >> 56);
    transform();
    for (i = 0; i < 4; ++i) {
      hash[i] = (state_[0] >> (24 - i * 8)) & 0xff;
      hash[i + 4] = (state_[1] >> (24 - i * 8)) & 0xff;
      hash[i + 8] = (state_[2] >> (24 - i * 8)) & 0xff;
      hash[i + 12] = (state_[3] >> (24 - i * 8)) & 0xff;
      hash[i + 16] = (state_[4] >> (24 - i * 8)) & 0xff;
      hash[i + 20] = (state_[5] >> (24 - i * 8)) & 0xff;
      hash[i + 24] = (state_[6] >> (24 - i * 8)) & 0xff;
      hash[i + 28] = (state_[7] >> (24 - i * 8)) & 0xff;
    }
  }

 private:
  void reset() {
    datalen_ = 0;
    bitlen_ = 0;
    state_ = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
              0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  }

  static uint32_t rotr(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

  void transform() {
    static const uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4,
        0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe,
        0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f,
        0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
        0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc,
        0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
        0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116,
        0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7,
        0xc67178f2};
    uint32_t m[64];
    for (uint32_t i = 0, j = 0; i < 16; ++i, j += 4)
      m[i] = (data_[j] << 24) | (data_[j + 1] << 16) | (data_[j + 2] << 8) | (data_[j + 3]);
    for (uint32_t i = 16; i < 64; ++i) {
      uint32_t s0 = rotr(m[i - 15], 7) ^ rotr(m[i - 15], 18) ^ (m[i - 15] >> 3);
      uint32_t s1 = rotr(m[i - 2], 17) ^ rotr(m[i - 2], 19) ^ (m[i - 2] >> 10);
      m[i] = m[i - 16] + s0 + m[i - 7] + s1;
    }
    uint32_t a = state_[0], b = state_[1], c = state_[2], d = state_[3];
    uint32_t e = state_[4], f = state_[5], g = state_[6], h = state_[7];
    for (uint32_t i = 0; i < 64; ++i) {
      uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
      uint32_t ch = (e & f) ^ ((~e) & g);
      uint32_t temp1 = h + S1 + ch + k[i] + m[i];
      uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
      uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
      uint32_t temp2 = S0 + maj;
      h = g;
      g = f;
      f = e;
      e = d + temp1;
      d = c;
      c = b;
      b = a;
      a = temp1 + temp2;
    }
    state_[0] += a;
    state_[1] += b;
    state_[2] += c;
    state_[3] += d;
    state_[4] += e;
    state_[5] += f;
    state_[6] += g;
    state_[7] += h;
  }

  std::array<unsigned char, 64> data_{};
  uint32_t datalen_ = 0;
  uint64_t bitlen_ = 0;
  std::array<uint32_t, 8> state_{};
};

void secure_random(unsigned char* buf, size_t len) {
#if defined(_WIN32)
  NTSTATUS st = BCryptGenRandom(nullptr, buf, static_cast<ULONG>(len),
                                BCRYPT_USE_SYSTEM_PREFERRED_RNG);
  if (st < 0) throw std::runtime_error("BCryptGenRandom failed");
#else
  std::ifstream urandom("/dev/urandom", std::ios::binary);
  if (!urandom.read(reinterpret_cast<char*>(buf), static_cast<std::streamsize>(len))) {
    throw std::runtime_error("failed to read /dev/urandom");
  }
#endif
}

std::string base64_std(const unsigned char* data, size_t len) {
  static const char* tbl =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out;
  out.reserve(((len + 2) / 3) * 4);
  for (size_t i = 0; i < len; i += 3) {
    unsigned int n = static_cast<unsigned int>(data[i]) << 16;
    if (i + 1 < len) n |= static_cast<unsigned int>(data[i + 1]) << 8;
    if (i + 2 < len) n |= static_cast<unsigned int>(data[i + 2]);
    out.push_back(tbl[(n >> 18) & 63]);
    out.push_back(tbl[(n >> 12) & 63]);
    out.push_back(i + 1 < len ? tbl[(n >> 6) & 63] : '=');
    out.push_back(i + 2 < len ? tbl[n & 63] : '=');
  }
  return out;
}

}  // namespace

namespace Pkce {

std::string base64_url(const unsigned char* data, size_t len) {
  std::string s = base64_std(data, len);
  while (!s.empty() && s.back() == '=') s.pop_back();
  for (char& c : s) {
    if (c == '+') c = '-';
    else if (c == '/') c = '_';
  }
  return s;
}

std::string generate_code_verifier(int length) {
  if (length < 43 || length > 128) throw std::out_of_range("PKCE verifier length must be 43..128");
  std::vector<unsigned char> bytes(static_cast<size_t>(length));
  secure_random(bytes.data(), bytes.size());
  std::string b64 = base64_url(bytes.data(), bytes.size());
  if (static_cast<int>(b64.size()) < length) {
    // pad with more random if truncated oddly (shouldn't happen often)
    while (static_cast<int>(b64.size()) < length) {
      unsigned char extra[16];
      secure_random(extra, sizeof(extra));
      b64 += base64_url(extra, sizeof(extra));
    }
  }
  return b64.substr(0, static_cast<size_t>(length));
}

std::string code_challenge_s256(const std::string& verifier) {
  Sha256 sha;
  sha.update(reinterpret_cast<const unsigned char*>(verifier.data()), verifier.size());
  unsigned char hash[32];
  sha.final(hash);
  return base64_url(hash, 32);
}

std::string generate_nonce() {
  unsigned char bytes[24];
  secure_random(bytes, sizeof(bytes));
  auto n = base64_url(bytes, sizeof(bytes));
  if (static_cast<int>(n.size()) < MinStateNonceLength)
    throw std::runtime_error("nonce too short");
  return n;
}

std::string generate_state() {
  unsigned char bytes[24];
  secure_random(bytes, sizeof(bytes));
  auto s = base64_url(bytes, sizeof(bytes));
  if (static_cast<int>(s.size()) < MinStateNonceLength)
    throw std::runtime_error("state too short");
  return s;
}

std::string basic_auth_header(const std::string& client_id, const std::string& client_secret) {
  std::string raw = client_id + ":" + client_secret;
  auto b64 = base64_std(reinterpret_cast<const unsigned char*>(raw.data()), raw.size());
  return "Basic " + b64;
}

std::unordered_map<std::string, std::string> redact_headers(
    const std::unordered_map<std::string, std::string>& headers) {
  std::unordered_map<std::string, std::string> out;
  for (const auto& kv : headers) {
    std::string key = kv.first;
    std::string lower = key;
    for (char& c : lower)
      if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    out[key] = (lower == "authorization") ? "[REDACTED]" : kv.second;
  }
  return out;
}

}  // namespace Pkce
}  // namespace datev
