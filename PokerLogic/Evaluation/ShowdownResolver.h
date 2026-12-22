#pragma once

#include <array>
#include <vector>

#include "../Models/Player.h"
#include "../Models/Pot.h"
#include "ShowdownPlayerResult.h"

class ShowdownResolver
{
public:
    /**
     * @brief Evaluează o singură dată fiecare jucător eligibil pentru poturi.
     */
    static std::vector<ShowdownPlayerResult> evaluatePlayers(
        const std::array<Player, 5>& players,
        const std::vector<Pot>& pots,
        const std::vector<Card>& communityCards
    );

    /**
     * @brief Determină câștigătorii unui pot, inclusiv egalitățile.
     */
    static std::vector<int> determineWinners(
        const Pot& pot,
        const std::vector<ShowdownPlayerResult>& evaluatedPlayers
    );
};
