#include "config.hpp"

#include "cJSON.h"
#include "platform/platform.hpp"
#include "util/fs.hpp"
#include "util/json.hpp"

namespace openpsapp {
namespace {
constexpr const char *kSystemLanguages[] = {
    "ja-JP",   "en-US", "fr-FR", "es-ES", "de-DE", "it-IT", "nl-NL", "pt-PT", "ru-RU", "ko-KR",  "zh-Hant",
    "zh-Hans", "fi-FI", "sv-SE", "da-DK", "no-NO", "pl-PL", "pt-BR", "en-GB", "tr-TR", "es-419", "ar-AE",
    "fr-CA",   "cs-CZ", "hu-HU", "el-GR", "ro-RO", "th-TH", "vi-VN", "id-ID", "uk-UA",
};

std::string Serialize(const Config &cfg) {
    JsonWriter w;
    w.BeginObject()
        .Int("port", cfg.port)
        .String("language", cfg.language)
        .Bool("debug", cfg.debug)
        .String("server", cfg.server)
        .Bool("updateCheck", cfg.update_check)
        .EndObject();
    return w.take() + "\n";
}
}

Config LoadOrCreateConfig(const std::string &path, std::string *warning) {
    Config cfg;
    std::string text;
    if (!fs::ReadFile(path, &text, 64 * 1024)) {
        if (!fs::WriteFileAtomic(path, Serialize(cfg)) && warning) *warning = "could not write default " + path;
        return cfg;
    }

    cJSON *root = cJSON_ParseWithLength(text.data(), text.size());
    if (!cJSON_IsObject(root)) {
        if (warning) *warning = path + " is not a JSON object; using defaults";
        cJSON_Delete(root);
        return cfg;
    }

    if (const cJSON *v = cJSON_GetObjectItemCaseSensitive(root, "port"); cJSON_IsNumber(v)) {
        if (v->valueint > 0 && v->valueint < 65536) cfg.port = v->valueint;
        else if (warning) *warning = "port out of range ignored";
    }
    if (const cJSON *v = cJSON_GetObjectItemCaseSensitive(root, "language"); cJSON_IsString(v) && *v->valuestring) {
        cfg.language = v->valuestring;
    }
    if (const cJSON *v = cJSON_GetObjectItemCaseSensitive(root, "debug"); cJSON_IsBool(v)) {
        cfg.debug = cJSON_IsTrue(v);
    }
    if (const cJSON *v = cJSON_GetObjectItemCaseSensitive(root, "server"); cJSON_IsString(v)) {
        cfg.server = v->valuestring;
    }
    if (const cJSON *v = cJSON_GetObjectItemCaseSensitive(root, "updateCheck"); cJSON_IsBool(v)) {
        cfg.update_check = cJSON_IsTrue(v);
    }
    cJSON_Delete(root);
    return cfg;
}

bool SetUpdateCheck(const std::string &path, bool enabled) {
    std::string text;
    if (!fs::ReadFile(path, &text, 64 * 1024)) {
        Config cfg;
        cfg.update_check = enabled;
        return fs::WriteFileAtomic(path, Serialize(cfg));
    }
    cJSON *root = cJSON_ParseWithLength(text.data(), text.size());
    if (!cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return false;
    }
    cJSON_DeleteItemFromObjectCaseSensitive(root, "updateCheck");
    cJSON_AddBoolToObject(root, "updateCheck", enabled);
    char *printed = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (!printed) return false;
    std::string out = std::string(printed) + "\n";
    cJSON_free(printed);
    return fs::WriteFileAtomic(path, out);
}

std::string CloudServer(const Config &cfg) { return cfg.server.empty() ? kOfficialServer : cfg.server; }

std::string ResolveLanguage(const std::string &configured) {
    if (!configured.empty() && configured != "auto") return configured;
    int id = platform::SystemLanguageId();
    constexpr int kCount = sizeof(kSystemLanguages) / sizeof(kSystemLanguages[0]);
    return id >= 0 && id < kCount ? kSystemLanguages[id] : "en-US";
}

}
