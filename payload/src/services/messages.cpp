#include "services/messages.hpp"

#include <cstdio>

namespace openpsapp::messages {

namespace {
struct Texts {
    const char *started;
    const char *already_running;
    const char *port_busy;
    const char *tile_installed;
    const char *update_available;
};

constexpr Texts kPortuguese = {
    "OpenPSApp %s by marcelorsdd · porta %d",
    "OpenPSApp já está rodando",
    "OpenPSApp: a porta %d está em uso por outro app",
    "OpenPSApp instalado na aba Mídia",
    "OpenPSApp %s disponível · %s/download · by marcelorsdd",
};
constexpr Texts kSpanish = {
    "OpenPSApp %s by marcelorsdd · puerto %d",
    "OpenPSApp ya se está ejecutando",
    "OpenPSApp: el puerto %d está en uso por otra app",
    "OpenPSApp añadido a la pestaña Multimedia",
    "OpenPSApp %s disponible · %s/download · by marcelorsdd",
};
constexpr Texts kEnglish = {
    "OpenPSApp %s by marcelorsdd · port %d",
    "OpenPSApp is already running",
    "OpenPSApp: port %d is used by another app",
    "OpenPSApp added to the Media tab",
    "OpenPSApp %s available · %s/download · by marcelorsdd",
};

const Texts &For(const std::string &language) {
    if (language.rfind("pt", 0) == 0) return kPortuguese;
    if (language.rfind("es", 0) == 0) return kSpanish;
    return kEnglish;
}
}

std::string Text(Id id, const std::string &language, int port) {
    const Texts &t = For(language);
    const char *format = id == Id::AlreadyRunning ? t.already_running
                         : id == Id::PortBusy     ? t.port_busy
                                                  : t.tile_installed;
    char buf[160];
    std::snprintf(buf, sizeof(buf), format, port);
    return buf;
}

std::string Started(const std::string &language, const std::string &version, int port) {
    char buf[200];
    std::snprintf(buf, sizeof(buf), For(language).started, version.c_str(), port);
    return buf;
}

std::string UpdateAvailable(const std::string &language, const std::string &version, const std::string &host) {
    char buf[300];
    std::snprintf(buf, sizeof(buf), For(language).update_available, version.c_str(), host.c_str());
    return buf;
}

}
