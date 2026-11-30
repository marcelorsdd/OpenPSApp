#include "services/app_version.hpp"

#include <cctype>

namespace openpsapp {
namespace {
bool ReadNumber(const std::string &s, size_t *i, int *out) {
    size_t start = *i;
    int value = 0;
    while (*i < s.size() && std::isdigit(static_cast<unsigned char>(s[*i])) && *i - start < 6) {
        value = value * 10 + (s[*i] - '0');
        ++*i;
    }
    if (*i == start || (*i < s.size() && std::isdigit(static_cast<unsigned char>(s[*i])))) return false;
    *out = value;
    return true;
}

bool SuffixChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '-'; }
}

std::optional<AppVersion> ParseAppVersion(const std::string &value) {
    if (value.size() < 6 || value[0] != 'v') return std::nullopt;
    AppVersion v;
    size_t i = 1;
    if (!ReadNumber(value, &i, &v.major) || i >= value.size() || value[i++] != '.') return std::nullopt;
    if (!ReadNumber(value, &i, &v.minor) || i >= value.size() || value[i++] != '.') return std::nullopt;
    if (!ReadNumber(value, &i, &v.patch)) return std::nullopt;
    if (i == value.size()) return v;
    if (value[i] != '-' || i + 1 == value.size()) return std::nullopt;
    for (size_t j = i + 1; j < value.size(); ++j) {
        if (!SuffixChar(value[j])) return std::nullopt;
    }
    v.dev = true;
    return v;
}

bool IsNewer(const std::string &latest, const std::string &current) {
    auto a = ParseAppVersion(latest);
    auto b = ParseAppVersion(current);
    if (!a || !b || a->dev || b->dev) return false;
    if (a->major != b->major) return a->major > b->major;
    if (a->minor != b->minor) return a->minor > b->minor;
    return a->patch > b->patch;
}

}
