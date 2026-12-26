#include "designs.hpp"

namespace mm {

std::vector<const Design*> designsFor(Game game) {
    std::vector<const Design*> out;
    for (const auto& d : kDesigns)
        if (d.game == game) out.push_back(&d);
    return out;
}

const Design& chosenDesign(Game game, const DesignChoices& choices) {
    const auto all = designsFor(game);
    auto it = choices.find(std::string(gameInfo(game).key));
    if (it != choices.end())
        for (const auto* d : all)
            if (d->id == it->second) return *d;
    return *all.front();
}

}  // namespace mm
