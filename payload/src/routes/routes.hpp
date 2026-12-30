#pragma once

#include <cstdint>
#include <functional>
#include <string>

#include "config.hpp"
#include "http/http.hpp"

namespace openpsapp::update {
class UpdateChecker;
}

namespace openpsapp::routes {
using CheckerFn = std::function<update::UpdateChecker *()>;

struct Context {
    std::string version;
    std::string data_dir;
    Config config;
    std::string language;
};

void RegisterAll(http::Router &router, const Context &ctx);

void RegisterHealth(http::Router &router, const Context &ctx);
void RegisterProfile(http::Router &router, const Context &ctx);
void RegisterGames(http::Router &router, const Context &ctx);
void RegisterTrophies(http::Router &router, const Context &ctx);
void RegisterIcons(http::Router &router, const Context &ctx);
void RegisterDebug(http::Router &router, const Context &ctx);
void RegisterDiagnostics(http::Router &router, const Context &ctx);
void RegisterWeb(http::Router &router, const Context &ctx);
void RegisterCloud(http::Router &router, const Context &ctx);
void RegisterUpdate(http::Router &router, const Context &ctx);
void RegisterUpdate(http::Router &router, const std::string &config_path, CheckerFn checker);

bool ServedByOpenPSApp(uint16_t port);
bool FromApp(const http::Request &req);

}
