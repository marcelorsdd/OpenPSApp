#pragma once

#include <condition_variable>
#include <functional>
#include <mutex>
#include <optional>
#include <string>

#include "cloud/client.hpp"

namespace openpsapp::routes {
struct Context;
}

namespace openpsapp::update {
struct LatestRelease {
    std::string version;
    std::string published_at;
    std::string release_url;
    std::string download_url;
    std::string notes;
};

std::optional<LatestRelease> ParseLatest(const std::string &json);

std::string DownloadHost(const std::string &server);

class UpdateChecker {
public:
    using NotifyFn = std::function<void(const LatestRelease &)>;

    UpdateChecker(std::string server, std::string current, std::string state_path, cloud::Transport transport,
                  NotifyFn notify, bool enabled = true);

    bool Check();
    void SetEnabled(bool enabled);
    bool Enabled() const;
    std::string StatusJson() const;
    void Wait(int seconds);

private:
    std::string server_;
    std::string current_;
    std::string state_path_;
    cloud::Transport transport_;
    NotifyFn notify_;
    mutable std::mutex mu_;
    std::condition_variable wake_;
    bool woken_ = false;
    bool enabled_;
    std::optional<LatestRelease> latest_;
    std::string checked_at_;
    std::string last_notified_;
};

void Start(const routes::Context &ctx);

UpdateChecker *Checker();

}
