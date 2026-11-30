#pragma once

#include <string>

namespace openpsapp {
inline constexpr const char *kOfficialServer = "https://openpsapp.com";

struct Config {
    int port = 7777;
    std::string language = "auto";
    bool debug = false;
    std::string server;
    bool update_check = true;
};

Config LoadOrCreateConfig(const std::string &path, std::string *warning);

bool SetUpdateCheck(const std::string &path, bool enabled);

std::string ResolveLanguage(const std::string &configured);

std::string CloudServer(const Config &cfg);

}
