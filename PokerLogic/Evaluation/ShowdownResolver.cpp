#include "ShowdownResolver.h"

#include "HandEvaluator.h"

#include <stdexcept>

std::vector<ShowdownPlayerResult> ShowdownResolver::evaluatePlayers(
    const std::array<Player, 5>& players,
    const std::vector<Pot>& pots,
    const std::vector<Card>& communityCards
)
{
    std::vector<ShowdownPlayerResult> evaluatedPlayers;

    for (const Pot& pot : pots)
    {
        for (int playerIndex : pot.eligiblePlayers)
        {
            bool alreadyEvaluated = false;

            for (const ShowdownPlayerResult& result : evaluatedPlayers)
            {
                if (result.playerIndex == playerIndex)
                {
                    alreadyEvaluated = true;
                    break;
                }
            }

            if (alreadyEvaluated)
                continue;

            const auto& privateCards =
                players[playerIndex].getPrivateCards();

            if (!privateCards.has_value())
                throw std::logic_error(
                    "Eligible player has no private cards"
                );

            const HandResult handResult = HandEvaluator::evaluateHand(
                *privateCards,
                communityCards
            );

            evaluatedPlayers.push_back({
                playerIndex,
                *privateCards,
                handResult
                });
        }
    }

    return evaluatedPlayers;
}

std::vector<int> ShowdownResolver::determineWinners(
    const Pot& pot,
    const std::vector<ShowdownPlayerResult>& evaluatedPlayers
)
{
    if (pot.eligiblePlayers.empty())
        throw std::logic_error("Pot has no eligible players");

    const auto findPlayerResult =
        [&evaluatedPlayers](int playerIndex)
        -> const ShowdownPlayerResult&
        {
            for (const ShowdownPlayerResult& result : evaluatedPlayers)
            {
                if (result.playerIndex == playerIndex)
                    return result;
            }

            throw std::logic_error("Missing evaluated player result");
        };

    int bestPlayerIndex = pot.eligiblePlayers.front();
    HandResult bestHand =
        findPlayerResult(bestPlayerIndex).handResult;

    std::vector<int> winners{ bestPlayerIndex };

    for (std::size_t i = 1; i < pot.eligiblePlayers.size(); ++i)
    {
        const int playerIndex = pot.eligiblePlayers[i];
        const HandResult& currentHand =
            findPlayerResult(playerIndex).handResult;

        const HandComparison comparison =
            HandEvaluator::compareHands(currentHand, bestHand);

        if (comparison == HandComparison::FirstWins)
        {
            winners.clear();
            winners.push_back(playerIndex);
            bestHand = currentHand;
        }
        else if (comparison == HandComparison::Tie)
        {
            winners.push_back(playerIndex);
        }
    }

    return winners;
}
