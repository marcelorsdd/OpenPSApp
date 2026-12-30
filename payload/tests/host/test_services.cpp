#include <unistd.h>

#include <cstdlib>
#include <map>

#include "fixture.hpp"
#include "platform/platform.hpp"
#include "services/hidden.hpp"
#include "services/icons.hpp"
#include "services/library.hpp"
#include "services/tile.hpp"
#include "test.hpp"
#include "util/fs.hpp"

using namespace openpsapp;

namespace {
GamePlaytime Game(const char *title_id, const char *name) {
    GamePlaytime g;
    g.title_id = title_id;
    g.name = name;
    return g;
}

TrophySet Set(const char *id, const char *name) {
    TrophySet s;
    s.id = id;
    s.name = name;
    return s;
}

std::string LinkedSet(const std::map<std::string, std::string> &links, const std::string &title_id) {
    auto it = links.find(title_id);
    return it == links.end() ? "" : it->second;
}
}

TEST(games_without_npbind_link_to_the_trophy_list_with_the_same_name) {
    std::vector<GamePlaytime> games = {Game("PPSA38500", "Grand Theft Auto VI"),
                                       Game("PPSA00002", "Marvel's Spider-Man 2")};
    std::vector<TrophySet> sets = {Set("NPWR00010_00", "GRAND THEFT AUTO\u2122 VI"),
                                   Set("NPWR00011_00", "Marvel\u2019s Spider-Man\u00ae 2")};
    std::map<std::string, std::string> links = MatchSetsByName(games, sets, {});
    CHECK_EQ(links.size(), size_t(2));
    CHECK_EQ(LinkedSet(links, "PPSA38500"), std::string("NPWR00010_00"));
    CHECK_EQ(LinkedSet(links, "PPSA00002"), std::string("NPWR00011_00"));
}

TEST(name_match_keeps_npbind_links_and_their_trophy_lists) {
    std::vector<GamePlaytime> games = {Game("PPSA01234", "Astro Test"), Game("CUSA00001", "Astro Test")};
    std::vector<TrophySet> sets = {Set("NPWR00001_00", "Astro Test")};
    std::map<std::string, std::string> links = MatchSetsByName(games, sets, {{"PPSA01234", "NPWR00001_00"}});
    CHECK_EQ(links.size(), size_t(0));
}

TEST(name_match_leaves_ambiguous_and_empty_names_unlinked) {
    std::vector<GamePlaytime> two_games = {Game("CUSA00001", "Same Name"), Game("PPSA00001", "Same Name")};
    CHECK_EQ(MatchSetsByName(two_games, {Set("NPWR00001_00", "Same Name")}, {}).size(), size_t(0));

    std::vector<TrophySet> two_sets = {Set("NPWR00001_00", "Same Name"), Set("NPWR00002_00", "same name")};
    CHECK_EQ(MatchSetsByName({Game("PPSA00001", "Same Name")}, two_sets, {}).size(), size_t(0));

    CHECK_EQ(MatchSetsByName({Game("PPSA00003", "\u2122")}, {Set("NPWR00003_00", "")}, {}).size(), size_t(0));
}

TEST(name_match_treats_marks_as_spaces_and_survives_broken_utf8) {
    std::vector<GamePlaytime> marked = {Game("PPSA00004", "Spider-Man\u00ae2")};
    CHECK_EQ(MatchSetsByName(marked, {Set("NPWR00004_00", "Spider-Man 2")}, {}).size(), size_t(1));

    std::string broken_name = std::string("Game ") + '\xe2' + "ab";
    std::vector<GamePlaytime> broken = {Game("PPSA00005", broken_name.c_str())};
    CHECK_EQ(MatchSetsByName(broken, {Set("NPWR00005_00", "Game ab")}, {}).size(), size_t(1));
}

TEST(library_links_games_by_npbind_first_then_by_name) {
    Library lib;
    GamePlaytime astro = Game("PPSA01234", "Astro Test");
    astro.metadata_dir = "/mnt/ext0/user/app/PPSA01234/sce_sys";
    lib.playtime.games = {astro, Game("PPSA38500", "Grand Theft Auto VI"), Game("CUSA00001", "Astro Test")};
    lib.trophies.sets = {Set(fixture::kSetId, "Astro Test"), Set("NPWR00010_00", "Grand Theft Auto\u2122 VI")};

    LinkGamesToSets(lib);
    CHECK_EQ(lib.set_for_title.size(), size_t(2));
    CHECK_EQ(LinkedSet(lib.set_for_title, "PPSA01234"), std::string(fixture::kSetId));
    CHECK_EQ(LinkedSet(lib.set_for_title, "PPSA38500"), std::string("NPWR00010_00"));
    CHECK_EQ(LinkedSet(lib.title_for_set, "NPWR00010_00"), std::string("PPSA38500"));
}

TEST(trophy_set_lookup_prefers_app_db_path_and_falls_back_to_internal) {
    CHECK_EQ(TrophySetForTitle("PPSA01234", "/mnt/ext0/user/app/PPSA01234/sce_sys"), std::string(fixture::kSetId));
    CHECK_EQ(TrophySetForTitle("PPSA01234", ""), std::string(""));
    CHECK_EQ(TrophySetForTitle("PPSA05555", ""), std::string(fixture::kCorruptSetId));
    CHECK_EQ(TrophySetForTitle("PPSA05555", "/user/app/../../etc"), std::string(fixture::kCorruptSetId));
    CHECK_EQ(TrophySetForTitle("PPSA99999", ""), std::string(""));
}

TEST(trophy_set_lookup_reads_the_system_appmeta_copy) {
    CHECK_EQ(TrophySetForTitle("PPSA06666", ""), std::string(fixture::kSetId));
    std::string source;
    CHECK_EQ(TrophySetForTitle("CUSA06667", "", &source), std::string(fixture::kSetId));
    CHECK_EQ(source, std::string("systemAppmeta"));
}

TEST(icon_ids_follow_location_and_file_version) {
    icons::Location a{"/x/icon.png", 0, -1, "10-1"};
    icons::Location b = a;
    b.version = "10-2";
    std::string id = icons::Register(a);
    CHECK_EQ(id.size(), size_t(32));
    CHECK_EQ(icons::Register(a), id);
    CHECK(icons::Register(b) != id);
    CHECK(icons::Find(id).has_value());
    CHECK_EQ(icons::Url(a), "/api/v1/icons/" + id);
    CHECK_EQ(icons::Url({}), std::string(""));
}

TEST(hidden_games_persist_and_leave_the_totals) {
    std::string data_dir = platform::Root() + "/data/openpsapp";
    fs::EnsureDir(data_dir);
    hidden::Load(data_dir);
    setenv("OPENPSAPP_USER", fixture::kUserHex, 1);
    auto lib = CurrentLibrary("pt-BR");

    ProfileTotals before = lib->Totals();
    CHECK_EQ(before.games, int64_t(3));
    CHECK_EQ(before.playtime_seconds, int64_t(10860));

    CHECK(hidden::Set("PPSA01234", true));
    ProfileTotals hidden_totals = lib->Totals();
    CHECK_EQ(hidden_totals.games, int64_t(2));
    CHECK_EQ(hidden_totals.playtime_seconds, int64_t(3660));
    CHECK_EQ(hidden_totals.trophies.total, before.trophies.total);

    hidden::Load(data_dir);
    CHECK(hidden::Contains("PPSA01234"));
    CHECK(hidden::Set("PPSA01234", false));
    CHECK(!hidden::Contains("PPSA01234"));
    unsetenv("OPENPSAPP_USER");
}

TEST(tile_counts_as_installed_once_its_appmeta_exists) {
    CHECK(!tile::GetStatus().installed);
    std::string appmeta = platform::Root() + "/user/appmeta/" + tile::kTitleId;
    CHECK(fs::EnsureDir(appmeta));
    CHECK(tile::GetStatus().installed);
    rmdir(appmeta.c_str());
}

TEST(earned_trophies_list_newest_first_across_sets) {
    setenv("OPENPSAPP_USER", fixture::kUserHex, 1);
    auto lib = CurrentLibrary("pt-BR");
    std::vector<EarnedTrophy> earned = lib->EarnedTrophies(SIZE_MAX);
    CHECK_EQ(earned.size(), size_t(2));
    if (earned.size() == 2) {
        CHECK_EQ(earned[0].trophy->id, 1);
        CHECK_EQ(earned[0].set->id, std::string(fixture::kSetId));
        CHECK_EQ(earned[1].trophy->id, 3);
    }
    CHECK_EQ(lib->EarnedTrophies(1).size(), size_t(1));
    unsetenv("OPENPSAPP_USER");
}
