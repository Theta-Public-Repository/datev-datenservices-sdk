# DATEV Datenservices — C++ SDK

A small modern **C++17** SDK to integrate DATEV cloud data services (OAuth PKCE,
booking/document/invoice data services, Accounting Data Exchange) from native
apps. Feature parity with the C# and Python SDKs in this tree.

## What's included

- Catalog (sandbox/production): issuers, fallback URLs, platform hosts, fach scopes
- **PKCE** + `OAuthPkceClient` (authorize URL, callback, refresh, revoke/disconnect)
- Static `redirect_uri` validation (no templates)
- `InMemoryTokenStore` (swap for encrypted storage in production)
- Connection status helpers (`connected` / `expiring` / `disconnected`) + Berlin clock
- Service client stubs (list clients, EXTF import, document upload, DXSO, exchange)
- Thin **C API** in `include/datev/datev_c.h` for C projects

## HTTP backend

| Platform | Transport |
|----------|-----------|
| **Windows** | **WinHTTP** (no extra install) |
| Linux / macOS | **libcurl** (`find_package(CURL)`) |

## Build

Requires CMake ≥ 3.16 and a C++17 compiler.

```bash
cd cpp
cmake -S . -B build -DDATEV_SDK_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Shared library: `-DDATEV_SDK_BUILD_SHARED=ON`.

## Quick C++ usage

```cpp
#include "datev/datev.hpp"
using namespace datev;

OAuthClientConfig cfg{ /* client_id, secret, redirect_uri */ };
cfg.environment = EnvironmentKind::Sandbox;

auto store = std::make_shared<InMemoryTokenStore>();
OAuthPkceClient oauth(cfg, store);
auto [url, session] = oauth.start_authorize(ServiceKeys::Buchungsdatenservice);
auto record = oauth.complete_callback(code, state);
```

See `examples/connect_sample.cpp` and env vars `DATEV_CLIENT_ID`,
`DATEV_CLIENT_SECRET`, `DATEV_REDIRECT_URI`.

## C API

```c
#include "datev/datev_c.h"
datev_oauth* o = datev_oauth_create(...);
datev_oauth_start_authorize(o, "buchungsdatenservice", DATEV_TOKEN_SHORT, NULL, &url, &state);
datev_oauth_complete_callback(o, code, state);
datev_oauth_destroy(o);
```

## Notes

1. `redirect_uri` must be the **exact static** portal registration.
2. Long-lived tokens require a **bestand** from `GET /clients`.
3. Previous refresh tokens are revoked best-effort before storing a new one.
4. Do not ship secrets in source; prefer OS keychain / vault for tokens.

Align with `docs/oauth-pkce.en.md` for the shared OAuth contract.
