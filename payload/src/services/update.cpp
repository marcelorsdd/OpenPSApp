#include "services/update.hpp"

#include <chrono>
#include <exception>
#include <memory>

#include "cJSON.h"
#include "config.hpp"
#include "net/ca_roots.hpp"
#include "platform/platform.hpp"
#include "routes/routes.hpp"
#include "services/app_version.hpp"
#include "services/messages.hpp"
#include "util/fs.hpp"
#include "util/json.hpp"
#include "util/log.hpp"
#include "util/thread.hpp"
#include "util/timeutil.hpp"

namespace openpsapp::update {
namespace {
constexpr size_t kMaxNotes = 16384;
constexpr int kTimeoutMs = 15000;
constexpr int kFirstCheckSeconds = 30;
constexpr int kIntervalSeconds = 24 * 60 * 60;

std::unique_ptr<UpdateChecker> g_checker;

bool Https(const std::string &url) { return url.rfind("https://", 0) == 0; }

std::string CutUtf8(std::string text, size_t max) {
    if (text.size() <= max) return text;
    size_t cut = max;
    while (cut > 0 && (static_cast<unsigned char>(text[cut]) & 0xC0) == 0x80) cut--;
    text.resize(cut);
    return text;
}
}

std::optional<LatestRelease> ParseLatest(const std::string &json) {
    cJSON *root = cJSON_ParseWithLength(json.data(), json.size());
    if (!cJSON_IsObject(root)) {
        cJSON_Delete(root);
        return std::nullopt;
    }
    const cJSON *notes = cJSON_GetObjectItemCaseSensitive(root, "notes");
    LatestRelease out;
    out.version = JsonString(root, "version");
    out.published_at = JsonString(root, "publishedAt");
    out.release_url = JsonString(root, "releaseUrl");
    out.download_url = JsonString(root, "downloadUrl");
    bool has_notes = cJSON_IsString(notes);
    if (has_notes) out.notes = CutUtf8(notes->valuestring, kMaxNotes);
    cJSON_Delete(root);
    auto version = ParseAppVersion(out.version);
    if (!version || version->dev || out.published_at.empty() || !Https(out.release_url) || !Https(out.download_url) ||
        !has_notes) {
        return std::nullopt;
    }
    return out;
}

std::string DownloadHost(const std::string &server) {
    std::string host = server;
    size_t scheme = host.find("://");
    if (scheme != std::string::npos) host = host.substr(scheme + 3);
    while (!host.empty() && host.back() == '/') host.pop_back();
    return host;
}

UpdateChecker::UpdateChecker(std::string server, std::string current, std::string state_path,
                             cloud::Transport transport, NotifyFn notify, bool enabled)
    : server_(std::move(server)), current_(std::move(current)), state_path_(std::move(state_path)),
      transport_(std::move(transport)), notify_(std::move(notify)), enabled_(enabled) {
    while (!server_.empty() && server_.back() == '/') server_.pop_back();
    std::string text;
    if (fs::ReadFile(state_path_, &text, 4096)) {
        cJSON *root = cJSON_ParseWithLength(text.data(), text.size());
        last_notified_ = JsonString(root, "lastNotified");
        cJSON_Delete(root);
    }
}

bool UpdateChecker::Check() {
    if (!Enabled()) return false;
    net::HttpsRequest req;
    req.method = "GET";
    req.url = server_ + "/api/v1/app/latest";
    req.timeout_ms = kTimeoutMs;
    req.headers.push_back({"User-Agent", "OpenPSApp/" + current_});
    net::HttpsResponse r = transport_(req);
    if (!r.ok() || r.status != 200) {
        log::Info("update: check failed: %s",
                  r.error.empty() ? ("HTTP " + std::to_string(r.status)).c_str() : r.error.c_str());
        return false;
    }
    auto latest = ParseLatest(r.body);
    if (!latest) {
        log::Info("update: the server sent an answer OpenPSApp cannot read");
        return false;
    }
    bool announce = false;
    {
        std::lock_guard<std::mutex> lock(mu_);
        latest_ = latest;
        checked_at_ = timeutil::NowIso();
        if (IsNewer(latest->version, current_) && latest->version != last_notified_) {
            last_notified_ = latest->version;
            JsonWriter w;
            w.BeginObject().String("lastNotified", last_notified_).EndObject();
            if (!fs::WriteFileAtomic(state_path_, w.take()))
                log::Error("update: could not write %s", state_path_.c_str());
            announce = true;
        }
    }
    if (announce && notify_) notify_(*latest);
    return true;
}

void UpdateChecker::SetEnabled(bool enabled) {
    {
        std::lock_guard<std::mutex> lock(mu_);
        enabled_ = enabled;
        woken_ = enabled;
    }
    if (enabled) wake_.notify_all();
}

bool UpdateChecker::Enabled() const {
    std::lock_guard<std::mutex> lock(mu_);
    return enabled_;
}

std::string UpdateChecker::StatusJson() const {
    std::lock_guard<std::mutex> lock(mu_);
    JsonWriter w;
    w.BeginObject()
        .String("current", current_)
        .String("host", DownloadHost(server_))
        .Bool("enabled", enabled_)
        .Bool("available", enabled_ && latest_ && IsNewer(latest_->version, current_))
        .StringOrNull("checkedAt", checked_at_)
        .Key("latest");
    if (latest_) {
        w.BeginObject()
            .String("version", latest_->version)
            .String("publishedAt", latest_->published_at)
            .String("releaseUrl", latest_->release_url)
            .String("downloadUrl", latest_->download_url)
            .String("notes", latest_->notes)
            .EndObject();
    } else {
        w.Null();
    }
    w.EndObject();
    return w.take();
}

void UpdateChecker::Wait(int seconds) {
    std::unique_lock<std::mutex> lock(mu_);
    wake_.wait_for(lock, std::chrono::seconds(seconds), [this] { return woken_; });
    woken_ = false;
}

void Start(const routes::Context &ctx) {
    if (g_checker) return;
    std::string server = CloudServer(ctx.config);
    std::string language = ctx.language;
    std::string host = DownloadHost(server);
    g_checker = std::make_unique<UpdateChecker>(
        server, ctx.version, ctx.data_dir + "/update.json",
        [](const net::HttpsRequest &request) { return net::HttpsSend(request, net::ProductionRoots()); },
        [language, host](const LatestRelease &latest) {
            platform::Notify(messages::UpdateAvailable(language, latest.version, host));
        },
        ctx.config.update_check);
    Spawn([] {
        g_checker->Wait(kFirstCheckSeconds);
        for (;;) {
            try {
                g_checker->Check();
            } catch (const std::exception &e) {
                log::Error("update: check failed: %s", e.what());
            }
            g_checker->Wait(kIntervalSeconds);
        }
    });
}

UpdateChecker *Checker() { return g_checker.get(); }

}
