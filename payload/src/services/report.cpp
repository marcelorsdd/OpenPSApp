#include "services/report.hpp"

#include <algorithm>

#include "formats/appdb.hpp"
#include "platform/platform.hpp"
#include "services/console_layout.hpp"
#include "services/tile.hpp"
#include "util/fs.hpp"

namespace openpsapp::report {
namespace {
Probe CountRows(const char *db_path, const std::string &table, const std::string &column, const std::string &pattern) {
    Probe probe;
    std::string path = platform::ConsolePath(db_path);
    if (!fs::IsNonEmptyFile(path)) return probe;
    probe.found = true;
    AppDb db;
    if (!db.Open(path, &probe.error, true)) return probe;
    std::vector<std::string> columns = db.Columns(table);
    if (std::find(columns.begin(), columns.end(), column) == columns.end()) {
        probe.error = table + " has no " + column;
        return probe;
    }
    bool ok = db.ForEachRow("SELECT COUNT(*) FROM " + table + " WHERE " + column + " LIKE ?", {pattern},
                            [&probe](const AppDb::Row &r) { probe.count = r.Int(0); });
    if (!ok) probe.error = "could not count rows in " + table;
    return probe;
}

std::string Counted(int64_t n, const char *one, const char *many) {
    return std::to_string(n) + " " + (n == 1 ? one : many);
}

std::vector<std::string> Warnings(const Report &r) {
    std::vector<std::string> out;
    if (!r.signed_in) out.push_back("no signed-in user");
    if (!r.playtime_error.empty()) out.push_back("playtime: " + r.playtime_error);
    if (r.games > 0 && r.with_playtime == 0) {
        out.push_back("no game has playtime (column: " + (r.played_column.empty() ? "none" : r.played_column) + ")");
    }
    if (r.earned_without_date > 0) {
        out.push_back(Counted(r.earned_without_date, "earned trophy has no date", "earned trophies have no date"));
    }
    if (r.set_errors > 0) {
        out.push_back(Counted(r.set_errors, "trophy list could not be read", "trophy lists could not be read"));
    }
    if (!r.unlinked.empty()) {
        out.push_back(Counted(static_cast<int64_t>(r.unlinked.size()), "game has no trophy list",
                              "games have no trophy list"));
    }
    return out;
}
}

Report Build(const Library &lib) {
    Report r;
    r.firmware = platform::FirmwareVersion();
    r.signed_in = lib.user.has_value();

    r.played_column = lib.playtime.played_column;
    r.last_played_column = lib.playtime.last_played_column;
    r.playtime_error = lib.playtime.error;
    for (const GamePlaytime &g : lib.playtime.games) {
        r.games++;
        if (g.playtime_seconds > 0) r.with_playtime++;
        if (!g.last_played_at.empty()) r.with_last_played++;
        if (!lib.set_for_title.count(g.title_id)) r.unlinked.push_back(g.title_id);
    }
    r.session_log = CountRows(layout::kSessionLogDb, "tbl_log", "event_id", "ApplicationSessionEnd%");

    r.sets = static_cast<int64_t>(lib.trophies.sets.size());
    r.set_errors = static_cast<int64_t>(lib.trophies.errors.size());
    for (const TrophySet &set : lib.trophies.sets) {
        for (const Trophy &t : set.trophies) {
            if (!t.earned) continue;
            r.earned++;
            if (t.earned_at == 0) r.earned_without_date++;
        }
    }
    r.trophy_notifications = CountRows(layout::kNotificationDb, "notification", "bundle_name", "local:Trophy");

    for (const auto &[title_id, source] : lib.link_source) r.links_by_source[source]++;
    r.tile_installed = tile::GetStatus().installed;
    r.warnings = Warnings(r);
    return r;
}

}
