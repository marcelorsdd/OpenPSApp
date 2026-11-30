#pragma once

#include <string>

namespace openpsapp::messages {

enum class Id { AlreadyRunning, PortBusy, TileInstalled };

std::string Text(Id id, const std::string &language, int port);

std::string Started(const std::string &language, const std::string &version, int port);

std::string UpdateAvailable(const std::string &language, const std::string &version, const std::string &host);

}
