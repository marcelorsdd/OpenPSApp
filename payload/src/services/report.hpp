#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "services/library.hpp"

namespace openpsapp::report {
struct Probe {
    bool found = false;
    int64_t count = -1;
    std::string error;
};

struct Report {
    std::string firmware;
    bool signed_in = false;

    std::string played_column;
    std::string last_played_column;
    std::string playtime_error;
    int64_t games = 0;
    int64_t with_playtime = 0;
    int64_t with_last_played = 0;
    Probe session_log;

    int64_t sets = 0;
    int64_t earned = 0;
    int64_t earned_without_date = 0;
    int64_t set_errors = 0;
    Probe trophy_notifications;

    std::map<std::string, int64_t> links_by_source;
    std::vector<std::string> unlinked;

    bool tile_installed = false;
    std::vector<std::string> warnings;
};

Report Build(const Library &lib);

}
