#include "services/messages.hpp"
#include "test.hpp"

using namespace openpsapp;

TEST(notifications_follow_the_console_language) {
    CHECK_EQ(messages::Started("pt-PT", "v0.3.5", 7777), std::string("OpenPSApp v0.3.5 by marcelorsdd · porta 7777"));
    CHECK_EQ(messages::Text(messages::Id::AlreadyRunning, "es-419", 7777),
             std::string("OpenPSApp ya se está ejecutando"));
    CHECK_EQ(messages::Text(messages::Id::TileInstalled, "en-GB", 7777),
             std::string("OpenPSApp added to the Media tab"));
    CHECK_EQ(messages::Text(messages::Id::PortBusy, "ja-JP", 7778),
             std::string("OpenPSApp: port 7778 is used by another app"));
}
