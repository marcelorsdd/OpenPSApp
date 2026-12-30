#include "services/library.hpp"

#include <algorithm>
#include <cctype>
#include <mutex>
#include <set>
#include <string_view>

#include "formats/npbind.hpp"
#include "services/console_layout.hpp"
#include "services/hidden.hpp"
#include "util/fs.hpp"
#include "util/log.hpp"
#include "util/stats.hpp"
#include "util/timeutil.hpp"

namespace openpsapp {
namespace {
std::string NormalizeTitle(std::string_view name) {
    std::string out;
    bool gap = false;
    auto keep = [&](std::string_view piece) {
        if (gap && !out.empty()) out += ' ';
        gap = false;
        out += piece;
    };
    for (size_t i = 0; i < name.size();) {
        unsigned char c = static_cast<unsigned char>(name[i]);
        if (c < 0x80) {
            if (std::isalnum(c)) {
                char lower = static_cast<char>(std::tolower(c));
                keep(std::string_view(&lower, 1));
            } else {
                gap = true;
            }
            ++i;
            continue;
        }
        size_t len = c >= 0xf0 ? 4 : c >= 0xe0 ? 3 : c >= 0xc0 ? 2 : 1;
        for (size_t k = 1; k < len; ++k) {
            if (i + k >= name.size() || (static_cast<unsigned char>(name[i + k]) & 0xc0) != 0x80) len = 1;
        }
        std::string_view piece = name.substr(i, len);
        i += len;
        bool mark = len == 1 || piece == "\u2122" || piece == "\u00ae" || piece == "\u00a9" || piece == "\u00a0";
        if (mark || (piece.size() == 3 && piece[0] == '\xe2' && piece[1] == '\x80')) {
            gap = true;
            continue;
        }
        keep(piece);
    }
    return out;
}

void RegisterIcons(const Library &lib) {
    for (const GamePlaytime &g : lib.playtime.games) {
        icons::Register(g.icon);
        icons::Register(g.hero);
    }
    for (const TrophySet &set : lib.trophies.sets) {
        icons::Register(set.icon);
        for (const Trophy &t : set.trophies) icons::Register(t.icon);
    }
}

std::shared_ptr<const Library> Build(const std::optional<platform::User> &user, const std::string &language) {
    int64_t start = timeutil::NowMillis();
    auto lib = std::make_shared<Library>();
    lib->user = user;
    lib->playtime = CollectPlaytime(lib->user);
    lib->trophies = CollectTrophies(lib->user, language);
    LinkGamesToSets(*lib);
    RegisterIcons(*lib);

    for (const std::string &e : lib->trophies.errors) log::Error("trophies: %s", e.c_str());
    stats::Get().collections++;
    stats::Get().last_collect_ms = timeutil::NowMillis() - start;
    return lib;
}
}

ProfileTotals Library::Totals() const {
    ProfileTotals totals;
    for (const GamePlaytime &g : playtime.games) {
        if (hidden::Contains(g.title_id)) continue;
        totals.games++;
        totals.playtime_seconds += g.playtime_seconds;
    }
    for (const TrophySet &set : trophies.sets) totals.trophies.Add(set.Count());
    return totals;
}

std::vector<EarnedTrophy> Library::EarnedTrophies(size_t limit) const {
    std::vector<EarnedTrophy> out;
    for (const TrophySet &set : trophies.sets) {
        for (const Trophy &t : set.trophies) {
            if (t.earned) out.push_back({&set, &t});
        }
    }
    std::sort(out.begin(), out.end(), [](const EarnedTrophy &a, const EarnedTrophy &b) {
        if (a.trophy->earned_at != b.trophy->earned_at) return a.trophy->earned_at > b.trophy->earned_at;
        if (a.set->id != b.set->id) return a.set->id < b.set->id;
        return a.trophy->id < b.trophy->id;
    });
    if (out.size() > limit) out.resize(limit);
    return out;
}

std::string TrophySetForTitle(const std::string &title_id, const std::string &metadata_dir, std::string *source) {
    std::vector<std::pair<std::string, const char *>> files;
    if (!metadata_dir.empty() && metadata_dir[0] == '/' && metadata_dir.find("..") == std::string::npos) {
        files.emplace_back(metadata_dir + "/trophy2/npbind.dat", "appDb");
    }
    files.emplace_back(layout::InternalSceSys(title_id) + "/trophy2/npbind.dat", "app");
    files.emplace_back(layout::SystemAppMetaDir(title_id) + "/trophy2/npbind.dat", "systemAppmeta");
    files.emplace_back(layout::SystemAppMetaDir(title_id) + "/npbind.dat", "systemAppmeta");

    if (source) source->clear();
    for (const auto &[file, name] : files) {
        std::string data;
        if (!fs::ReadFile(platform::ConsolePath(file), &data, 64 * 1024)) continue;
        std::string id = ParseNpCommId(data);
        if (id.empty()) continue;
        if (source) *source = name;
        return id;
    }
    return "";
}

std::map<std::string, std::string> MatchSetsByName(const std::vector<GamePlaytime> &games,
                                                   const std::vector<TrophySet> &sets,
                                                   const std::map<std::string, std::string> &linked) {
    std::set<std::string> claimed;
    for (const auto &[title_id, set_id] : linked) claimed.insert(set_id);

    std::map<std::string, std::vector<std::string>> sets_by_name;
    for (const TrophySet &set : sets) {
        std::string key = NormalizeTitle(set.name);
        if (!key.empty() && !claimed.count(set.id)) sets_by_name[key].push_back(set.id);
    }
    std::map<std::string, std::vector<std::string>> games_by_name;
    for (const GamePlaytime &g : games) {
        std::string key = NormalizeTitle(g.name);
        if (!key.empty() && !linked.count(g.title_id)) games_by_name[key].push_back(g.title_id);
    }

    std::map<std::string, std::string> links;
    for (const auto &[key, titles] : games_by_name) {
        auto match = sets_by_name.find(key);
        if (titles.size() == 1 && match != sets_by_name.end() && match->second.size() == 1) {
            links[titles.front()] = match->second.front();
        }
    }
    return links;
}

void LinkGamesToSets(Library &lib) {
    auto link = [&lib](const std::string &title_id, const std::string &set_id, const std::string &source) {
        lib.set_for_title[title_id] = set_id;
        lib.title_for_set.emplace(set_id, title_id);
        lib.link_source[title_id] = source;
    };
    for (const GamePlaytime &g : lib.playtime.games) {
        std::string source;
        std::string set = TrophySetForTitle(g.title_id, g.metadata_dir, &source);
        if (!set.empty()) link(g.title_id, set, source);
    }
    for (const auto &[title_id, set_id] : MatchSetsByName(lib.playtime.games, lib.trophies.sets, lib.set_for_title)) {
        link(title_id, set_id, "name");
    }
}

std::shared_ptr<const Library> CurrentLibrary(const std::string &language) {
    static std::mutex mu;
    static std::shared_ptr<const Library> cached;
    static int64_t built_at = 0;

    std::optional<platform::User> user = platform::ForegroundUser();
    std::lock_guard<std::mutex> lock(mu);
    int64_t now = timeutil::NowUnix();
    bool same_user = cached && cached->user.has_value() == user.has_value() && (!user || cached->user->id == user->id);
    if (!same_user || now - built_at >= kLibraryTtlSec) {
        cached = Build(user, language);
        built_at = now;
    }
    return cached;
}

}
