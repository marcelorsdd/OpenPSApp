#pragma once

#include <string>

namespace openpsapp::layout {
constexpr const char *kAppDb = "/system_data/priv/mms/app.db";
constexpr const char *kNotificationDb = "/system_data/priv/mms/notification2.db";
constexpr const char *kSessionLogDb = "/system_data/priv/system_logger2/nobackup/database/sl2_log.db";

constexpr const char *kIconInfoPrefix = "tbl_iconinfo_";

constexpr const char *kTrophyConfDir = "/user/trophy2/nobackup/conf";
constexpr const char *kHomeDir = "/user/home";

inline std::string TrophyDataDir(const std::string &user_hex) {
    return std::string(kHomeDir) + "/" + user_hex + "/trophy2/nobackup/data";
}

inline std::string AppMetaDir(const std::string &title_id) { return "/user/appmeta/" + title_id; }

inline std::string InternalSceSys(const std::string &title_id) { return "/user/app/" + title_id + "/sce_sys"; }

inline std::string SystemAppMetaDir(const std::string &title_id) { return "/system_data/priv/appmeta/" + title_id; }

}
