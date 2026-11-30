#include "services/update.hpp"
#include "cJSON.h"
#include "config.hpp"
#include "routes/routes.hpp"

namespace openpsapp::routes {
void RegisterUpdate(http::Router &router, const std::string &config_path, CheckerFn checker) {
    router.Get("/api/v1/update", [checker](const http::Request &) {
        update::UpdateChecker *c = checker();
        if (!c) return http::Error(503, "not_ready");
        return http::Json(c->StatusJson());
    });

    router.Post("/api/v1/update/settings", [config_path, checker](const http::Request &req) {
        if (!FromApp(req)) return http::Error(403, "forbidden");
        update::UpdateChecker *c = checker();
        if (!c) return http::Error(503, "not_ready");
        cJSON *root = cJSON_ParseWithLength(req.body.data(), req.body.size());
        const cJSON *enabled = cJSON_GetObjectItemCaseSensitive(root, "enabled");
        bool valid = cJSON_IsBool(enabled);
        bool on = cJSON_IsTrue(enabled);
        cJSON_Delete(root);
        if (!valid) return http::Error(400, "invalid_body");
        if (!SetUpdateCheck(config_path, on)) return http::Error(500, "config_write_failed");
        c->SetEnabled(on);
        return http::Json(c->StatusJson());
    });
}

void RegisterUpdate(http::Router &router, const Context &ctx) {
    RegisterUpdate(router, ctx.data_dir + "/config.json", update::Checker);
}

}
