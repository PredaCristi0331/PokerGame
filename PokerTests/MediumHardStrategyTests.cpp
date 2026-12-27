#include <gtest/gtest.h>

#include <array>
#include <utility>
#include <vector>

#include "Strategies/HardStrategy.h"
#include "Strategies/MediumStrategy.h"

namespace
{
    Card c(CardRank rank, CardSuit suit)
    {
        return Card(rank, suit);
    }

    BotDecisionContext makeContext(
        std::array<Card, 2> privateCards,
        std::vector<Card> communityCards,
        GameStage stage,
        int callAmount,
        int potSize,
        int playerChips = 1000,
        int minimumRaiseAmount = 2,
        int playersWhoCanAct = 3,
        int playerIndex = 1,
        int dealerIndex = 0)
    {
        return BotDecisionContext{
            privateCards,
            std::move(communityCards),
            stage,
            callAmount,
            minimumRaiseAmount,
            playerChips,
            potSize,
            playersWhoCanAct,
            playersWhoCanAct,
            playerIndex,
            dealerIndex
        };
    }

    void expectDecision(
        const IBotStrategy& strategy,
        const BotDecisionContext& context,
        PlayerAction expectedAction,
        int expectedAmount)
    {
        const auto result = strategy.decideAction(context);
        EXPECT_EQ(result.first, expectedAction);
        EXPECT_EQ(result.second, expectedAmount);
    }

    std::array<Card, 2> pocketAces()
    {
        return {
            c(CardRank::Ace, CardSuit::Spades),
            c(CardRank::Ace, CardSuit::Hearts)
        };
    }

    std::array<Card, 2> weakSevenTwo()
    {
        return {
            c(CardRank::Seven, CardSuit::Spades),
            c(CardRank::Two, CardSuit::Diamonds)
        };
    }

    std::vector<Card> highCardRiver()
    {
        return {
            c(CardRank::Nine, CardSuit::Clubs),
            c(CardRank::Five, CardSuit::Diamonds),
            c(CardRank::Two, CardSuit::Spades),
            c(CardRank::Seven, CardSuit::Hearts),
            c(CardRank::Three, CardSuit::Clubs)
        };
    }

    std::vector<Card> fullHouseRiver()
    {
        return {
            c(CardRank::Ace, CardSuit::Clubs),
            c(CardRank::King, CardSuit::Diamonds),
            c(CardRank::King, CardSuit::Clubs),
            c(CardRank::Four, CardSuit::Hearts),
            c(CardRank::Five, CardSuit::Spades)
        };
    }
}

TEST(MediumStrategyTest, PreFlop_StrongHandBetsAndWeakHandChecks)
{
    MediumStrategy strategy;

    const auto strong = makeContext(
        pocketAces(), {}, GameStage::PreFlop, 0, 100);
    expectDecision(strategy, strong, PlayerAction::Bet, 45);

    const auto weak = makeContext(
        weakSevenTwo(), {}, GameStage::PreFlop, 0, 100);
    expectDecision(strategy, weak, PlayerAction::Check, 0);
}

TEST(MediumStrategyTest, PreFlop_StrongHandRaisesWhenAffordable)
{
    MediumStrategy strategy;

    const auto canRaise = makeContext(
        pocketAces(), {}, GameStage::PreFlop, 10, 100, 55);
    expectDecision(strategy, canRaise, PlayerAction::Raise, 45);

    const auto cannotRaise = makeContext(
        pocketAces(), {}, GameStage::PreFlop, 10, 100, 54);
    expectDecision(strategy, cannotRaise, PlayerAction::Call, 0);
}

TEST(MediumStrategyTest, PreFlop_UsesPotOddsForCallOrFold)
{
    MediumStrategy strategy;

    const auto affordableCall = makeContext(
        weakSevenTwo(), {}, GameStage::PreFlop, 5, 95);
    expectDecision(strategy, affordableCall, PlayerAction::Call, 0);

    const auto expensiveCall = makeContext(
        weakSevenTwo(), {}, GameStage::PreFlop, 20, 80);
    expectDecision(strategy, expensiveCall, PlayerAction::Fold, 0);
}

TEST(MediumStrategyTest, PreFlop_GoesAllInWhenCallUsesAllRemainingChips)
{
    MediumStrategy strategy;

    const auto context = makeContext(
        pocketAces(), {}, GameStage::PreFlop, 20, 80, 20);
    expectDecision(strategy, context, PlayerAction::AllIn, 0);
}

TEST(MediumStrategyTest, River_StrongHandRaisesAndFallsBackToCall)
{
    MediumStrategy strategy;
    const auto aces = pocketAces();
    const auto board = fullHouseRiver();

    const auto canRaise = makeContext(
        aces, board, GameStage::River, 10, 100, 55);
    expectDecision(strategy, canRaise, PlayerAction::Raise, 45);

    const auto cannotRaise = makeContext(
        aces, board, GameStage::River, 10, 100, 54);
    expectDecision(strategy, cannotRaise, PlayerAction::Call, 0);
}

TEST(MediumStrategyTest, River_WeakHandCallsSmallOddsAndFoldsLargeOdds)
{
    MediumStrategy strategy;
    const auto holeCards = weakSevenTwo();
    const auto board = highCardRiver();

    const auto smallOdds = makeContext(
        holeCards, board, GameStage::River, 10, 90);
    expectDecision(strategy, smallOdds, PlayerAction::Call, 0);

    const auto largeOdds = makeContext(
        holeCards, board, GameStage::River, 20, 80);
    expectDecision(strategy, largeOdds, PlayerAction::Fold, 0);
}

TEST(MediumStrategyTest, Bet_IsClampedToMinimumRaise)
{
    MediumStrategy strategy;

    const auto context = makeContext(
        pocketAces(), {}, GameStage::PreFlop, 0, 4, 100, 10);
    expectDecision(strategy, context, PlayerAction::Bet, 10);
}

TEST(HardStrategyTest, PreFlop_StrongHandBetsAndWeakHandChecks)
{
    HardStrategy strategy;

    const auto strong = makeContext(
        pocketAces(), {}, GameStage::PreFlop, 0, 100);
    expectDecision(strategy, strong, PlayerAction::Bet, 70);

    const auto weak = makeContext(
        weakSevenTwo(), {}, GameStage::PreFlop, 0, 100);
    expectDecision(strategy, weak, PlayerAction::Check, 0);
}

TEST(HardStrategyTest, PreFlop_StrongHandRaisesWhenAffordable)
{
    HardStrategy strategy;

    const auto canRaise = makeContext(
        pocketAces(), {}, GameStage::PreFlop, 10, 100, 70);
    expectDecision(strategy, canRaise, PlayerAction::Raise, 60);

    const auto cannotRaise = makeContext(
        pocketAces(), {}, GameStage::PreFlop, 10, 100, 69);
    expectDecision(strategy, cannotRaise, PlayerAction::Call, 0);
}

TEST(HardStrategyTest, PreFlop_GoesAllInWhenCallUsesAllRemainingChips)
{
    HardStrategy strategy;

    const auto context = makeContext(
        pocketAces(), {}, GameStage::PreFlop, 20, 80, 20);
    expectDecision(strategy, context, PlayerAction::AllIn, 0);
}

TEST(HardStrategyTest, River_WeakHandCallsSmallOddsAndFoldsLargeOdds)
{
    HardStrategy strategy;
    const auto holeCards = weakSevenTwo();
    const auto board = highCardRiver();

    const auto smallOdds = makeContext(
        holeCards, board, GameStage::River, 10, 90);
    expectDecision(strategy, smallOdds, PlayerAction::Call, 0);

    const auto largeOdds = makeContext(
        holeCards, board, GameStage::River, 20, 80);
    expectDecision(strategy, largeOdds, PlayerAction::Fold, 0);
}

TEST(HardStrategyTest, River_FullHouseRaisesAndFallsBackToCall)
{
    HardStrategy strategy;
    const auto aces = pocketAces();
    const auto board = fullHouseRiver();

    const auto canRaise = makeContext(
        aces, board, GameStage::River, 10, 100, 70);
    expectDecision(strategy, canRaise, PlayerAction::Raise, 60);

    const auto cannotRaise = makeContext(
        aces, board, GameStage::River, 10, 100, 69);
    expectDecision(strategy, cannotRaise, PlayerAction::Call, 0);
}

TEST(HardStrategyTest, Bet_IsClampedToMinimumRaise)
{
    HardStrategy strategy;

    const auto context = makeContext(
        pocketAces(), {}, GameStage::PreFlop, 0, 4, 100, 10);
    expectDecision(strategy, context, PlayerAction::Bet, 10);
}

TEST(HardStrategyTest, StrongHandChecksWhenOnlyOnePlayerCanAct)
{
    HardStrategy strategy;

    const auto context = makeContext(
        pocketAces(), {}, GameStage::PreFlop, 0, 100,
        1000, 2, 1);
    expectDecision(strategy, context, PlayerAction::Check, 0);
}