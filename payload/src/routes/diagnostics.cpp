#include "platform/platform.hpp"
#include "routes/routes.hpp"
#include "services/library.hpp"
#include "services/report.hpp"
#include "util/json.hpp"

namespace openpsapp::routes {
namespace {
void WriteProbe(JsonWriter &w, std::string_view key, const report::Probe &probe) {
    w.BeginObject(key)
        .Bool("found", probe.found)
        .Int("count", probe.count)
        .StringOrNull("error", probe.error)
        .EndObject();
}

http::Response Diagnostics(const Context &ctx) {
    report::Report r = report::Build(*CurrentLibrary(ctx.language));
    JsonWriter w;
    w.BeginObject()
        .String("app", ctx.version)
        .String("platform", platform::Name())
        .StringOrNull("firmware", r.firmware)
        .Bool("signedIn", r.signed_in);

    w.BeginObject("playtime")
        .StringOrNull("column", r.played_column)
        .StringOrNull("lastPlayedColumn", r.last_played_column)
        .Int("games", r.games)
        .Int("withPlaytime", r.with_playtime)
        .Int("withLastPlayed", r.with_last_played)
        .StringOrNull("error", r.playtime_error)
        .EndObject();
    WriteProbe(w, "sessionLog", r.session_log);

    w.BeginObject("trophies")
        .Int("sets", r.sets)
        .Int("earned", r.earned)
        .Int("earnedWithoutDate", r.earned_without_date)
        .Int("unreadable", r.set_errors)
        .EndObject();
    WriteProbe(w, "trophyNotifications", r.trophy_notifications);

    w.BeginObject("links").BeginObject("bySource");
    for (const auto &[source, count] : r.links_by_source) w.Int(source, count);
    w.EndObject().BeginArray("unlinked");
    for (const std::string &title_id : r.unlinked) w.String(title_id);
    w.EndArray().EndObject();

    w.Bool("tileInstalled", r.tile_installed).BeginArray("warnings");
    for (const std::string &warning : r.warnings) w.String(warning);
    w.EndArray().EndObject();
    return http::Json(w.take());
}
}

void RegisterDiagnostics(http::Router &router, const Context &ctx) {
    router.Get("/api/v1/diagnostics", [&ctx](const http::Request &) { return Diagnostics(ctx); });
}

}
