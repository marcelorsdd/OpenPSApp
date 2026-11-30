#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "config.hpp"
#include "http/http.hpp"
#include "platform/platform.hpp"
#include "routes/routes.hpp"
#include "services/messages.hpp"
#include "services/update.hpp"
#include "test.hpp"
#include "util/fs.hpp"

using namespace openpsapp;

namespace {
constexpr const char *kLatest =
    R"({"version":"v0.3.6","publishedAt":"2026-12-05T18:00:00.000Z","releaseUrl":"https://github.com/marcelorsdd/OpenPSApp/releases/tag/v0.3.6","downloadUrl":"https://github.com/marcelorsdd/OpenPSApp/releases/download/v0.3.6/openpsapp.elf","notes":"### Fixed\n\n- Something"})";

struct Server {
    std::vector<net::HttpsRequest> seen;
    int status = 200;
    std::string body = kLatest;

    cloud::Transport transport() {
        return [this](const net::HttpsRequest &r) {
            seen.push_back(r);
            net::HttpsResponse out;
            out.status = status;
            out.body = body;
            return out;
        };
    }
};

std::string StatePath(const char *name) {
    std::string dir = platform::Root() + "/data";
    fs::EnsureDir(dir);
    std::string path = dir + "/" + name;
    std::remove(path.c_str());
    return path;
}

std::string Header(const net::HttpsRequest &r, const std::string &name) {
    for (const auto &[k, v] : r.headers)
        if (k == name) return v;
    return "";
}

bool Has(const std::string &text, const std::string &part) { return text.find(part) != std::string::npos; }
}

TEST(latest_release_answers_need_every_field_and_a_release_version) {
    auto latest = update::ParseLatest(kLatest);
    CHECK(latest.has_value());
    if (latest) {
        CHECK_EQ(latest->version, std::string("v0.3.6"));
        CHECK_EQ(latest->published_at, std::string("2026-12-05T18:00:00.000Z"));
        CHECK_EQ(latest->download_url,
                 std::string("https://github.com/marcelorsdd/OpenPSApp/releases/download/v0.3.6/openpsapp.elf"));
        CHECK_EQ(latest->notes, std::string("### Fixed\n\n- Something"));
    }
    CHECK(!update::ParseLatest("not json").has_value());
    CHECK(!update::ParseLatest(R"({"version":"v0.3.6"})").has_value());
    CHECK(
        !update::ParseLatest(
             R"({"version":"latest","publishedAt":"x","releaseUrl":"https://a","downloadUrl":"https://b","notes":""})")
             .has_value());
    CHECK(!update::ParseLatest(
               R"({"version":"v0.3.6","publishedAt":"x","releaseUrl":"http://a","downloadUrl":"https://b","notes":""})")
               .has_value());
    std::string long_notes =
        std::string(
            R"({"version":"v0.3.6","publishedAt":"x","releaseUrl":"https://a","downloadUrl":"https://b","notes":")") +
        std::string(20000, 'x') + "\"}";
    auto cut = update::ParseLatest(long_notes);
    CHECK(cut.has_value());
    if (cut) CHECK_EQ(cut->notes.size(), size_t(16384));
}

TEST(update_checker_asks_the_server_and_notifies_once_per_version) {
    std::string state = StatePath("update-once.json");
    Server server;
    std::vector<std::string> notified;
    auto notify = [&notified](const update::LatestRelease &l) { notified.push_back(l.version); };
    {
        update::UpdateChecker checker("https://api.openpsapp.test/", "v0.3.5", state, server.transport(), notify);
        CHECK(checker.Check());
        CHECK_EQ(server.seen.size(), size_t(1));
        CHECK_EQ(server.seen[0].method, std::string("GET"));
        CHECK_EQ(server.seen[0].url, std::string("https://api.openpsapp.test/api/v1/app/latest"));
        CHECK_EQ(Header(server.seen[0], "User-Agent"), std::string("OpenPSApp/v0.3.5"));
        CHECK(checker.Check());
        std::string status = checker.StatusJson();
        CHECK(Has(status, R"("current":"v0.3.5")"));
        CHECK(Has(status, R"("enabled":true)"));
        CHECK(Has(status, R"("available":true)"));
        CHECK(Has(status, R"("version":"v0.3.6")"));
        CHECK(Has(status, R"("checkedAt":"20)"));
        CHECK(Has(status, R"("host":"api.openpsapp.test")"));
    }
    update::UpdateChecker again("https://api.openpsapp.test", "v0.3.5", state, server.transport(), notify);
    CHECK(again.Check());
    CHECK_EQ(notified.size(), size_t(1));
    std::remove(state.c_str());
}

TEST(update_checker_stays_quiet_for_current_and_dev_builds) {
    Server server;
    int calls = 0;
    auto notify = [&calls](const update::LatestRelease &) { calls++; };
    update::UpdateChecker current("https://s", "v0.3.6", StatePath("update-current.json"), server.transport(), notify);
    CHECK(current.Check());
    CHECK(Has(current.StatusJson(), R"("available":false)"));
    update::UpdateChecker dev("https://s", "v0.3.5-2-gabc", StatePath("update-dev.json"), server.transport(), notify);
    CHECK(dev.Check());
    CHECK(Has(dev.StatusJson(), R"("available":false)"));
    CHECK_EQ(calls, 0);
}

TEST(update_checker_keeps_its_state_when_the_server_fails) {
    Server server;
    int calls = 0;
    update::UpdateChecker checker("https://s", "v0.3.5", StatePath("update-fail.json"), server.transport(),
                                  [&calls](const update::LatestRelease &) { calls++; });
    server.status = 503;
    server.body = R"({"error":"latest_unknown"})";
    CHECK(!checker.Check());
    CHECK(Has(checker.StatusJson(), R"("latest":null)"));
    server.status = 200;
    server.body = kLatest;
    CHECK(checker.Check());
    server.body = "garbage";
    CHECK(!checker.Check());
    CHECK(Has(checker.StatusJson(), R"("version":"v0.3.6")"));
    CHECK_EQ(calls, 1);
}

TEST(update_checker_sends_nothing_when_disabled) {
    Server server;
    update::UpdateChecker checker(
        "https://s", "v0.3.5", StatePath("update-off.json"), server.transport(), [](const update::LatestRelease &) {},
        false);
    CHECK(!checker.Check());
    CHECK(server.seen.empty());
    CHECK(Has(checker.StatusJson(), R"("enabled":false)"));
    checker.SetEnabled(true);
    CHECK(checker.Check());
    CHECK_EQ(server.seen.size(), size_t(1));
    CHECK(Has(checker.StatusJson(), R"("available":true)"));
    checker.SetEnabled(false);
    CHECK(Has(checker.StatusJson(), R"("available":false)"));
}

TEST(update_routes_report_status_and_save_the_setting) {
    std::string dir = platform::Root() + "/data";
    std::string config = dir + "/config-update-route.json";
    std::remove(config.c_str());
    std::string warning;
    LoadOrCreateConfig(config, &warning);
    Server server;
    update::UpdateChecker checker("https://s", "v0.3.5", StatePath("update-route.json"), server.transport(),
                                  [](const update::LatestRelease &) {});
    http::Router router;
    routes::RegisterUpdate(router, config, [&checker] { return &checker; });

    http::Request get;
    get.method = "GET";
    get.path = "/api/v1/update";
    http::Response status = router.Dispatch(get);
    CHECK_EQ(status.status, 200);
    CHECK(Has(status.body, R"("current":"v0.3.5")"));

    http::Request post;
    post.method = "POST";
    post.path = "/api/v1/update/settings";
    post.body = R"({"enabled":false})";
    CHECK_EQ(router.Dispatch(post).status, 403);

    post.headers["x-openpsapp"] = "1";
    http::Response off = router.Dispatch(post);
    CHECK_EQ(off.status, 200);
    CHECK(Has(off.body, R"("enabled":false)"));
    CHECK(!checker.Enabled());
    CHECK(!LoadOrCreateConfig(config, &warning).update_check);

    post.body = R"({"enabled":"no"})";
    http::Response bad = router.Dispatch(post);
    CHECK_EQ(bad.status, 400);
    CHECK(Has(bad.body, "invalid_body"));
    std::remove(config.c_str());
}

TEST(update_notifications_carry_the_version_and_the_author) {
    CHECK_EQ(messages::Started("pt-BR", "v0.3.5", 7777), std::string("OpenPSApp v0.3.5 by marcelorsdd · porta 7777"));
    CHECK_EQ(messages::Started("en-US", "v0.3.5", 7777), std::string("OpenPSApp v0.3.5 by marcelorsdd · port 7777"));
    CHECK_EQ(messages::Started("es-ES", "v0.3.5", 7778), std::string("OpenPSApp v0.3.5 by marcelorsdd · puerto 7778"));
    CHECK_EQ(messages::UpdateAvailable("pt-BR", "v0.3.6", "openpsapp.com"),
             std::string("OpenPSApp v0.3.6 disponível · openpsapp.com/download · by marcelorsdd"));
    CHECK_EQ(messages::UpdateAvailable("en-GB", "v0.3.6", "openpsapp.com"),
             std::string("OpenPSApp v0.3.6 available · openpsapp.com/download · by marcelorsdd"));
    CHECK_EQ(messages::UpdateAvailable("es-419", "v0.3.6", "openpsapp.com"),
             std::string("OpenPSApp v0.3.6 disponible · openpsapp.com/download · by marcelorsdd"));
    CHECK_EQ(update::DownloadHost("https://openpsapp.com/"), std::string("openpsapp.com"));
    CHECK_EQ(update::DownloadHost("http://192.168.1.5:3000"), std::string("192.168.1.5:3000"));
}
