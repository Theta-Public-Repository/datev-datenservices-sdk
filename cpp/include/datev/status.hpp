#pragma once

#include "models.hpp"

#include <optional>
#include <string>

namespace datev {

/// Ampel: connected | expiring (<24h remaining on RT) | disconnected.
ConnectionStatus derive_status(bool has_refresh_token,
                               const std::optional<TimePoint>& refresh_expires_at,
                               bool access_confirmed,
                               std::optional<TimePoint> now = std::nullopt);

/// Format as dd.MM.yyyy HH:mm in Europe/Berlin.
std::string format_berlin(const std::optional<TimePoint>& dt);

/// Human-readable remaining time, e.g. "in 6 h 12 min".
std::string humanize_remaining(const std::optional<TimePoint>& dt,
                               std::optional<TimePoint> now = std::nullopt);

}  // namespace datev
