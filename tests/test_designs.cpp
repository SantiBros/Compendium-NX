#include <set>

#include "designs.hpp"
#include "test.hpp"

using namespace mm;

TEST("designs: Persona 5 Royal has the new one, which it starts with, and the classic one") {
    auto all = designsFor(Game::P5R);
    CHECK_EQ(all.size(), size_t(2));
    CHECK_EQ(std::string(all[0]->name), std::string("New Design"));
    CHECK_EQ(std::string(all[1]->name), std::string("Classic Design"));
    CHECK_EQ(std::string(chosenDesign(Game::P5R, {}).id), std::string("new"));
}

TEST("designs: the player's choice is used; one this version doesn't know falls back to the first") {
    CHECK_EQ(std::string(chosenDesign(Game::P5R, {{"p5r", "classic"}}).id), std::string("classic"));
    CHECK_EQ(std::string(chosenDesign(Game::P5R, {{"p5r", "from-the-future"}}).id), std::string("new"));
    CHECK_EQ(std::string(chosenDesign(Game::P5R, {{"p4g", "classic"}}).id), std::string("new"));  // another game's
}

TEST("designs: a game's ids are all different, and the classic look has nothing of the new one") {
    for (const auto& g : kGames) {
        std::set<std::string_view> ids;
        for (const auto* d : designsFor(g.game)) CHECK(ids.insert(d->id).second);
    }
    const auto& l = chosenDesign(Game::P5R, {{"p5r", "classic"}}).look;
    CHECK(l.header == HeaderStyle::Classic);
    CHECK(!l.mainMenu && !l.redStage && !l.listOnRight && !l.paperPane && !l.strikeRows && !l.sectionIndex);
    CHECK(!l.framedPictures && !l.cutLongNames && !l.factSlips && !l.noteCards);
    CHECK(!l.redSections && !l.searchGuide && !l.groupLaterGames);
}
