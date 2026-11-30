#pragma once

#include <optional>
#include <string>

namespace openpsapp {
struct AppVersion {
    int major = 0;
    int minor = 0;
    int patch = 0;
    bool dev = false;
};

std::optional<AppVersion> ParseAppVersion(const std::string &value);

bool IsNewer(const std::string &latest, const std::string &current);

}
