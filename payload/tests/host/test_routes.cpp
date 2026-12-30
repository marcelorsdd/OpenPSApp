#include <cstdlib>

#include "fixture.hpp"
#include "helpers.hpp"
#include "routes/debug.hpp"
#include "services/diagnostics.hpp"
#include "services/hidden.hpp"
#include "services/playtime.hpp"
#include "test.hpp"
#include "util/fs.hpp"

using namespace openpsapp;

namespace {
std::string FirstIconUrl(const std::string &body) {
    size_t at = body.find("\"iconUrl\":\"");
    if (at == std::string::npos) return "";
    at += 11;
    return body.substr(at, body.find('"', at) - at);
}
}

TEST(web_serves_the_embedded_page_gzipped) {
    test::App app;
    http::Response page = test::Get(app.router, "/");
    CHECK_EQ(page.status, 200);
    CHECK_EQ(page.content_type, std::string("text/html; charset=utf-8"));
    CHECK_EQ(page.content_encoding, std::string("gzip"));
    CHECK(page.body.size() > 2 && page.body.compare(0, 2, "\x1f\x8b") == 0);
    CHECK_EQ(page.cache_control, std::string("no-cache"));
    CHECK_EQ(test::Get(app.router, "/assets/missing.js").status, 404);
    CHECK_EQ(test::Get(app.router, "/api/v1/nope").status, 404);
}

TEST(web_serves_root_files_without_caching) {
    test::App app;
    http::Response page = test::Get(app.router, "/index.html");
    CHECK_EQ(page.status, 200);
    CHECK_EQ(page.cache_control, std::string("no-cache"));
    CHECK_EQ(test::Get(app.router, "/missing.txt").status, 404);
}

TEST(health_reports_the_console_language) {
    test::App app;
    app.ctx.language = "es-419";
    CHECK(test::Get(app.router, "/api/v1/health").body.find("\"language\":\"es-419\"") != std::string::npos);
}

TEST(debug_routes_are_off_unless_enabled) {
    test::App off;
    CHECK_EQ(test::Get(off.router, "/api/v1/debug/stats").status, 404);
    CHECK_EQ(test::Get(off.router, "/api/v1/debug/file?path=/system_data/priv/mms/app.db").status, 404);
    CHECK_EQ(test::Get(off.router, "/api/v1/health").status, 200);

    test::App on(true);
    CHECK_EQ(test::Get(on.router, "/api/v1/debug/stats").status, 200);
    CHECK_EQ(test::Get(on.router, "/api/v1/debug/file?path=/etc/passwd").status, 403);
}

TEST(debug_paths_are_allowlisted) {
    CHECK(routes::IsAllowedDebugPath("/system_data/priv/mms/app.db"));
    CHECK(routes::IsAllowedDebugPath("/user/trophy2/nobackup/conf/NPWR00001_00/TROPHY.UCP"));
    CHECK(routes::IsAllowedDebugPath("/user/home"));
    CHECK(routes::IsAllowedDebugPath("/user/home/1eb71bbd"));
    CHECK(routes::IsAllowedDebugPath("/user/home/1eb71bbd/trophy2/nobackup/data/NPWR00001_00/TRPTITLE.DAT"));
    CHECK(routes::IsAllowedDebugPath("/user/appmeta/PPSA01234/icon0.png"));
    CHECK(routes::IsAllowedDebugPath("/user/app/PPSA03671/sce_sys/trophy2/npbind.dat"));

    CHECK(!routes::IsAllowedDebugPath("/user/home/1eb71bbd/savedata/x"));
    CHECK(!routes::IsAllowedDebugPath("/user/trophy2/../home/x"));
    CHECK(!routes::IsAllowedDebugPath("/data/openpsapp/config.json"));
    CHECK(!routes::IsAllowedDebugPath("/system_data/priv/mmsx"));
    CHECK(!routes::IsAllowedDebugPath("/user/app/PPSA03671/eboot.bin"));
    CHECK(!routes::IsAllowedDebugPath("/user/app/PPSA03671/data/sce_sys/x"));
    CHECK(!routes::IsAllowedDebugPath("relative/path"));
    CHECK(!routes::IsAllowedDebugPath("/etc/passwd"));
}

TEST(debug_routes_refuse_encoded_traversal) {
    test::App app(true);
    for (const char *target : {"/api/v1/debug/file?path=/user/trophy2/%2e%2e/home/x",
                               "/api/v1/debug/file?path=%2Fuser%2Ftrophy2%2F%2E%2E%2F%2E%2E%2Fetc%2Fpasswd",
                               "/api/v1/debug/ls?path=/user/appmeta/%2e%2e",
                               "/api/v1/debug/ls?path=/user/home/1eb71bbd/trophy2/..%2F..%2Fsavedata",
                               "/api/v1/debug/ls?path=/user/appmeta/.%2e/..%2e"}) {
        http::Response res = test::Get(app.router, target);
        CHECK_EQ(res.status, 403);
        CHECK_EQ(res.body, std::string(R"({"error":"path_not_allowed"})"));
    }
    CHECK_EQ(test::Get(app.router, "/api/v1/debug/%2e%2e/file?path=/user/appmeta").status, 404);
    CHECK_EQ(test::Get(app.router, "/%2e%2e/%2e%2e/etc/passwd").status, 404);
    CHECK_EQ(test::Get(app.router, "/api/v1/debug/ls?path=%2Fuser%2Fappmeta").status, 200);
}

TEST(debug_sources_describe_app_db_tables) {
    test::App app(true);
    std::string body = test::Get(app.router, "/api/v1/debug/sources").body;
    CHECK(body.find("\"appDb\":{\"path\":\"/system_data/priv/mms/app.db\",\"ok\":true") != std::string::npos);
    CHECK(body.find("\"details\":[{\"name\":\"tbl_") != std::string::npos);
}

TEST(debug_sources_sample_game_rows_before_system_apps) {
    bool found = false;
    for (const diagnostics::AppDbTable &t : diagnostics::InspectAppDb().details) {
        if (t.name != "tbl_iconinfo_0515316669") continue;
        found = true;
        CHECK_EQ(t.sample.size(), size_t(3));
        for (const auto &row : t.sample) CHECK(IsGameTitleId(row.front().second));
    }
    CHECK(found);
}

TEST(routes_link_games_and_sets_and_serve_trophy_icons) {
    setenv("OPENPSAPP_USER", fixture::kUserHex, 1);
    test::App app;

    CHECK(test::Get(app.router, "/api/v1/games/PPSA01234").body.find("\"trophySetId\":\"NPWR00001_00\"") !=
          std::string::npos);

    std::string set = test::Get(app.router, "/api/v1/trophy-sets/NPWR00001_00").body;
    CHECK(set.find("\"titleId\":\"PPSA01234\"") != std::string::npos);
    CHECK(set.find("\"progress\":77") != std::string::npos);
    CHECK(set.find("\"gold\":{\"earned\":1,\"total\":1}") != std::string::npos);

    std::string trophies = test::Get(app.router, "/api/v1/trophy-sets/NPWR00001_00/trophies").body;
    CHECK(trophies.find("\"earnedAt\":\"2025-11-07T20:00:00Z\"") != std::string::npos);
    std::string icon_url = FirstIconUrl(trophies);
    CHECK(!icon_url.empty());

    http::Response icon = test::Get(app.router, icon_url);
    CHECK_EQ(icon.status, 200);
    std::string bytes;
    fs::ReadRange(icon.file_path, icon.file_offset, icon.file_length, &bytes);
    CHECK_EQ(bytes, std::string("\x89PNG\r\n\x1a\ntrop0000", 16));

    CHECK_EQ(test::Get(app.router, "/api/v1/trophy-sets/NPWR99999_00").status, 404);
    CHECK_EQ(test::Get(app.router, "/api/v1/icons/00000000000000000000000000000000").status, 404);
    CHECK(test::Get(app.router, "/api/v1/profile").body.find("\"earned\":2,\"total\":4") != std::string::npos);
    unsetenv("OPENPSAPP_USER");
}

TEST(hide_and_unhide_routes_update_the_game_and_profile) {
    hidden::Load(platform::Root() + "/data/openpsapp");
    setenv("OPENPSAPP_USER", fixture::kUserHex, 1);
    test::App app;

    CHECK(test::Get(app.router, "/api/v1/profile").body.find("\"games\":3,\"playtimeSeconds\":10860") !=
          std::string::npos);
    http::Response hid = test::AppPost(app.router, "/api/v1/games/PPSA01234/hide");
    CHECK_EQ(hid.status, 200);
    CHECK(hid.body.find("\"hidden\":true") != std::string::npos);
    CHECK(test::Get(app.router, "/api/v1/profile").body.find("\"games\":2,\"playtimeSeconds\":3660") !=
          std::string::npos);

    CHECK_EQ(test::AppPost(app.router, "/api/v1/games/PPSA01234/unhide").status, 200);
    CHECK(test::Get(app.router, "/api/v1/games/PPSA01234").body.find("\"hidden\":false") != std::string::npos);
    CHECK_EQ(test::AppPost(app.router, "/api/v1/games/PPSA00000/hide").status, 404);
    unsetenv("OPENPSAPP_USER");
}

TEST(hide_and_unhide_require_the_openpsapp_header) {
    hidden::Load(platform::Root() + "/data/openpsapp");
    setenv("OPENPSAPP_USER", fixture::kUserHex, 1);
    test::App app;
    for (const char *action : {"hide", "unhide"}) {
        std::string target = std::string("/api/v1/games/PPSA01234/") + action;
        CHECK_EQ(test::Call(app.router, "POST", target).status, 403);
        CHECK_EQ(test::Call(app.router, "POST", target, {{"x-openpsapp", "0"}}).status, 403);
        CHECK_EQ(test::Call(app.router, "POST", target, {{"x-openpsapp", "true"}}).status, 403);
        CHECK_EQ(test::Call(app.router, "POST", target, {{"content-type", "application/x-www-form-urlencoded"}}).status,
                 403);
        CHECK_EQ(test::Call(app.router, "POST", "/api/v1/games/PPSA00000/" + std::string(action)).status, 403);
    }
    CHECK(!hidden::Contains("PPSA01234"));
    CHECK(test::Get(app.router, "/api/v1/games/PPSA01234").body.find("\"hidden\":false") != std::string::npos);
    http::Request phone;
    phone.method = "POST";
    phone.path = "/api/v1/games/PPSA01234/hide";
    phone.peer = "192.168.1.20";
    phone.headers = {{"host", "192.168.1.10:7777"}, {"x-openpsapp", "1"}};
    CHECK_EQ(app.router.Dispatch(phone).status, 200);
    CHECK(hidden::Contains("PPSA01234"));
    CHECK_EQ(test::AppPost(app.router, "/api/v1/games/PPSA01234/unhide").status, 200);
    unsetenv("OPENPSAPP_USER");
}

TEST(debug_identity_compares_console_ids_with_trophy_files) {
    setenv("OPENPSAPP_USER", fixture::kUserHex, 1);
    setenv("OPENPSAPP_ACCOUNT_ID", fixture::kAccountIdHex, 1);
    setenv("OPENPSAPP_DEVICE_ID", "ffffffffffffffffffffffffffffffff", 1);
    test::App app(true);
    std::string body = test::Get(app.router, "/api/v1/debug/identity").body;
    CHECK(body.find("\"set\":\"NPWR00001_00\",\"ok\":true") != std::string::npos);
    CHECK(body.find("\"userIdMatches\":true,\"accountIdMatches\":true,\"deviceIdMatches\":false") != std::string::npos);
    unsetenv("OPENPSAPP_USER");
    unsetenv("OPENPSAPP_ACCOUNT_ID");
    unsetenv("OPENPSAPP_DEVICE_ID");
}

TEST(games_carry_hero_art_and_earned_trophies_route_lists_them) {
    setenv("OPENPSAPP_USER", fixture::kUserHex, 1);
    test::App app;
    std::string game = test::Get(app.router, "/api/v1/games/PPSA01234").body;
    CHECK(game.find("\"heroUrl\":\"/api/v1/icons/") != std::string::npos);
    CHECK(test::Get(app.router, "/api/v1/games/PPSA05555").body.find("\"heroUrl\":null") != std::string::npos);

    std::string all = test::Get(app.router, "/api/v1/trophies/earned").body;
    CHECK(all.find("\"setId\":\"NPWR00001_00\",\"setName\":\"Astro Teste\",\"titleId\":\"PPSA01234\"") !=
          std::string::npos);
    CHECK(all.find("\"id\":1,") != std::string::npos);
    CHECK(all.find("\"id\":3,") != std::string::npos);
    CHECK(all.find("\"id\":1,") < all.find("\"id\":3,"));

    std::string one = test::Get(app.router, "/api/v1/trophies/earned?limit=1").body;
    CHECK(one.find("\"id\":1,") != std::string::npos);
    CHECK(one.find("\"id\":3,") == std::string::npos);
    CHECK_EQ(test::Get(app.router, "/api/v1/trophies/recent").status, 404);
    unsetenv("OPENPSAPP_USER");
}
