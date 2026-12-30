#include <algorithm>
#include <cstdlib>

#include "fixture.hpp"
#include "helpers.hpp"
#include "platform/platform.hpp"
#include "services/library.hpp"
#include "services/report.hpp"
#include "test.hpp"

using namespace openpsapp;

namespace {
GamePlaytime Played(const char *title_id, int64_t seconds, const char *last_played) {
    GamePlaytime g;
    g.title_id = title_id;
    g.name = title_id;
    g.playtime_seconds = seconds;
    g.last_played_at = last_played;
    return g;
}

Trophy Earned(int id, int64_t at) {
    Trophy t;
    t.id = id;
    t.earned = true;
    t.earned_at = at;
    return t;
}

bool HasWarning(const report::Report &r, const std::string &text) {
    return std::any_of(r.warnings.begin(), r.warnings.end(),
                       [&text](const std::string &w) { return w.find(text) != std::string::npos; });
}
}

TEST(firmware_version_reads_the_kernel_bcd_value) {
    CHECK_EQ(platform::FormatFirmwareVersion(0x09000000), std::string("9.00"));
    CHECK_EQ(platform::FormatFirmwareVersion(0x13600000), std::string("13.60"));
    CHECK_EQ(platform::FormatFirmwareVersion(0x06020000), std::string("6.02"));
    CHECK_EQ(platform::FormatFirmwareVersion(0), std::string(""));
}

TEST(trophy_set_lookup_names_the_folder_it_used) {
    std::string source;
    TrophySetForTitle("PPSA01234", "/mnt/ext0/user/app/PPSA01234/sce_sys", &source);
    CHECK_EQ(source, std::string("appDb"));
    TrophySetForTitle("PPSA05555", "", &source);
    CHECK_EQ(source, std::string("app"));
    TrophySetForTitle("PPSA06666", "", &source);
    CHECK_EQ(source, std::string("systemAppmeta"));
    TrophySetForTitle("PPSA99999", "", &source);
    CHECK_EQ(source, std::string(""));
}

TEST(report_counts_playtime_links_and_undated_trophies) {
    Library lib;
    lib.user = fixture::User();
    lib.playtime.played_column = "gltTotalPlayedTime";
    lib.playtime.last_played_column = "lastPlayedDateOnConsole";
    lib.playtime.games = {Played("PPSA00001", 0, "2026-12-28T15:00:00Z"), Played("PPSA00002", 0, ""),
                          Played("PPSA00003", 0, "")};
    TrophySet set;
    set.id = "NPWR00001_00";
    set.trophies = {Earned(1, 0), Earned(2, 1766934000), Trophy{}};
    lib.trophies.sets = {set};
    lib.trophies.errors = {"NPWR00002_00: T2PD page 0 fails its SHA-256"};
    lib.set_for_title = {{"PPSA00001", "NPWR00001_00"}, {"PPSA00002", "NPWR00009_00"}};
    lib.link_source = {{"PPSA00001", "name"}, {"PPSA00002", "systemAppmeta"}};

    report::Report r = report::Build(lib);
    CHECK_EQ(r.played_column, std::string("gltTotalPlayedTime"));
    CHECK_EQ(r.games, int64_t(3));
    CHECK_EQ(r.with_playtime, int64_t(0));
    CHECK_EQ(r.with_last_played, int64_t(1));
    CHECK_EQ(r.earned, int64_t(2));
    CHECK_EQ(r.earned_without_date, int64_t(1));
    CHECK_EQ(r.set_errors, int64_t(1));
    CHECK_EQ(r.links_by_source.at("name"), int64_t(1));
    CHECK_EQ(r.links_by_source.at("systemAppmeta"), int64_t(1));
    CHECK_EQ(r.unlinked.size(), size_t(1));
    CHECK_EQ(r.unlinked.empty() ? std::string() : r.unlinked.front(), std::string("PPSA00003"));

    CHECK(HasWarning(r, "no game has playtime"));
    CHECK(HasWarning(r, "1 earned trophy has no date"));
    CHECK(HasWarning(r, "1 trophy list could not be read"));
    CHECK(HasWarning(r, "1 game has no trophy list"));
    CHECK(!HasWarning(r, "no signed-in user"));
}

TEST(report_route_is_always_on_and_leaves_out_personal_ids) {
    setenv("OPENPSAPP_USER", fixture::kUserHex, 1);
    test::App app;
    http::Response res = test::Get(app.router, "/api/v1/diagnostics");
    CHECK_EQ(res.status, 200);
    CHECK(res.body.find("\"app\":\"test\"") != std::string::npos);
    CHECK(res.body.find("\"column\":\"playedTimeOnConsole\"") != std::string::npos);
    CHECK(res.body.find("\"sessionLog\":{\"found\":true,\"count\":3") != std::string::npos);
    CHECK(res.body.find("\"trophyNotifications\":{\"found\":true,\"count\":2") != std::string::npos);
    CHECK(res.body.find("\"warnings\":[") != std::string::npos);
    CHECK(res.body.find("tester") == std::string::npos);
    CHECK(res.body.find(fixture::kUserHex) == std::string::npos);
    CHECK(res.body.find(std::to_string(fixture::kUserId)) == std::string::npos);
    CHECK(res.body.find(fixture::kAccountIdHex) == std::string::npos);
    CHECK(res.body.find(fixture::kDeviceIdHex) == std::string::npos);
    unsetenv("OPENPSAPP_USER");
}
