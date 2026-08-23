# DATEV Datenservices — C++ SDK

Kleines, modernes **C++17**-SDK, damit du DATEV-Cloud-Datenservices (OAuth PKCE,
Buchungs-/Beleg-/Rechnungsdatenservice, Accounting Data Exchange) aus nativen
Apps anbinden kannst. Parität zu den C#- und Python-SDKs im gleichen Ordnerbaum.

## Was drin ist

- Katalog (Sandbox/Produktion): Issuer, Fallback-URLs, Platform-Hosts, Fach-Scopes
- **PKCE** + `OAuthPkceClient` (Authorize-URL, Callback, Refresh, Revoke/Disconnect)
- Statische `redirect_uri`-Prüfung (kein Template-Kram)
- `InMemoryTokenStore` (zum Starten; in Produktion bitte verschlüsselt ablegen)
- Status-Ampel (`connected` / `expiring` / `disconnected`) + Berlin-Zeitformat
- Service-Clients (Clients listen, EXTF-Import, Dokument-Upload, DXSO, Exchange)
- Dünne **C-API** in `include/datev/datev_c.h` für reine C-Projekte

## HTTP-Backend

| Plattform | Transport |
|-----------|-----------|
| **Windows** | **WinHTTP** (kein Extra-Install) |
| Linux / macOS | **libcurl** (`find_package(CURL)`) |

Kein cpp-httplib nötig — auf diesem Rechner ist WinHTTP der zuverlässigste Weg.

## Bauen

Voraussetzung: CMake ≥ 3.16, C++17-Compiler (MSVC 2019+, clang, gcc).

```bat
cd cpp
cmake -S . -B build -DDATEV_SDK_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Visual Studio 2022 (Community) bringt oft schon CMake mit, z. B. unter:

`C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe`

Shared Library:

```bat
cmake -S . -B build -DDATEV_SDK_BUILD_SHARED=ON
```

## C++ Kurzbeispiel

```cpp
#include "datev/datev.hpp"

using namespace datev;

OAuthClientConfig cfg;
cfg.client_id = "...";
cfg.client_secret = "...";
cfg.redirect_uri = "http://localhost:8765/callback";  // exakt wie im Portal
cfg.environment = EnvironmentKind::Sandbox;

auto store = std::make_shared<InMemoryTokenStore>();
OAuthPkceClient oauth(cfg, store);

auto [url, session] = oauth.start_authorize(ServiceKeys::Buchungsdatenservice);
// Browser öffnen → Callback mit code + state
auto record = oauth.complete_callback(code, state);
oauth.mark_short_connected(ServiceKeys::Buchungsdatenservice);

BuchungsdatenserviceClient api(record, cfg.client_id);
std::string clients_json = api.list_clients();
```

Siehe auch `examples/connect_sample.cpp` (liest `DATEV_CLIENT_ID` / `_SECRET` / `_REDIRECT_URI`).

## C-API Kurzbeispiel

```c
#include "datev/datev_c.h"

datev_oauth* o = datev_oauth_create(id, secret, "http://localhost:8765/callback",
                                    DATEV_ENV_SANDBOX);
char *url = NULL, *state = NULL;
datev_oauth_start_authorize(o, "buchungsdatenservice", DATEV_TOKEN_SHORT,
                            NULL, &url, &state);
/* ... Browser ... */
datev_oauth_complete_callback(o, code, state);
datev_free(url);
datev_free(state);
datev_oauth_destroy(o);
```

## Wichtige Hinweise

1. **`redirect_uri` muss statisch** sein — exakt der Wert aus dem DATEV Developer Portal.
2. Langzeit-Token brauchen einen **Bestand** (`datev:iam:client:{bestand}`) aus `GET /clients`.
3. Vor Speichern eines neuen Refresh-Tokens wird der alte best-effort revoked.
4. Tokens gehören in einen sicheren Store — `InMemoryTokenStore` ist nur Demo/Runtime.

## Layout

```
cpp/
  include/datev/   öffentliche Header (+ datev_c.h)
  src/             Implementierung
  tests/           assert-basierte Unit-Tests (PKCE, Status, Redirect)
  examples/        connect_sample
  CMakeLists.txt
```

Fragen / Erweiterungen: an die gleichen Verträge wie in `docs/oauth-pkce.md` halten.
