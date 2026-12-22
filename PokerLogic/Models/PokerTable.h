#pragma once

#include <array>
#include <memory>
#include <optional>
#include <vector>
#include <string>

#include "../Enums/BotDifficulty.h"
#include "../Enums/GameStage.h"
#include "../Enums/PlayerAction.h"
#include "../Evaluation/ShowdownResult.h"
#include "../Game/GameEvent.h"
#include "../Strategies/IBotStrategy.h"
#include "Player.h"
#include "Pot.h"
#include "Deck.h"

class PokerTable
{
public:
	PokerTable(const std::string& playerName, BotDifficulty difficulty);

	void startHand();

	bool processAction(int playerIndex, PlayerAction action, int amount);
	bool processNextBotTurn();

	int getCurrentPlayerIndex() const;
	const std::array<Player, 5>& getPlayers() const;
	const std::vector<Card>& getCommunityCards() const;
	GameStage getCurrentStage() const;
	int getPot() const;
	int getCurrentBet() const;
	int getMinimumRaiseAmount() const;

	int	getDealerIndex() const;
	int getSmallBlindPlayerIndex() const;
	int getBigBlindPlayerIndex() const;

	const std::optional<ShowdownResult>& getShowdownResult() const;

	bool isGameOver() const;

	std::vector<GameEvent> takeEvents();
private:
	bool processActionInternal(int playerIndex, PlayerAction action, int amount);

	void initializeDeck();

	void dealPrivateCards();

	int getCommunityCardsCount(GameStage stage) const;
	void dealCommunityCards(GameStage stage);

	bool shouldAdvanceStageAutomatically() const;

	void updatePlayerAfterBettingAction(int playerIndex);
	void addContribution(int playerIndex, int amount);
	void resetOtherPlayersActions(int playerIndex);
	void resetBettingRoundState();

	void validatePlayersHavePrivateCards() const;
	std::vector<int> getContributionLevels() const;
	std::vector<int> getEligiblePlayers(int contributionLevel) const;
	std::vector<Pot> buildPots(
		const std::vector<int>& contributionLevels,
		int& totalRefunded);
	void validatePots(const std::vector<Pot>& pots) const;
	void distributeRemainder(
		const std::vector<int>& winners,
		int remainder,
		int& totalDistributed);
	void distributeSinglePot(
		const Pot& pot,
		int& totalDistributed,
		const std::vector<ShowdownPlayerResult>& evaluatedPlayers
	);

	bool isRaiseReopened(int playerIndex) const;
	bool isActionValid(int playerIndex, PlayerAction action, int amount) const;
	bool hasPlayerCompletedBetting(int playerIndex) const;
	bool isBettingRoundComplete() const;

	void resetForNewBettingRound();
	void advanceStage();
	void awardPotToLastPlayer();
	void endHand();
	void resetPlayersForNewHand();
	void resetHand();
	void distributePot();
	void moveDealerButton();
	void postBlind(int playerIndex, int blindAmount);
	void determineBlindPositions(int playersWithChips, int numberOfPlayers);
	void postBlinds();
	void setFirstPlayerToAct();
	void advanceToNextPlayer();

	int getNextActivePlayer(int playerIndex) const;
	int getNextPlayerWhoCanAct(int playerIndex) const;
	int getPlayersInHandCount() const;
	int getPlayersWhoCanActCount() const;
	int getPlayersWithChipsCount() const;

	void addEvent(
		GameEventType type,
		int playerIndex = -1,
		int amount = 0,
		GameStage stage = GameStage::PreFlop,
		PlayerAction action = PlayerAction::Fold,
		const std::vector<Card>& cards = {}
	);

	std::vector<GameEvent> m_events;

	std::array<Player, 5> m_players;
	std::array<bool, 5> m_hasActed;
	std::array<int, 5> m_lastBetLevelWhenActed;
	std::array<int, 5> m_raiseReopenThreshold;

	Deck m_deck;
	std::vector<Card> m_communityCards;

	std::optional<ShowdownResult> m_showdownResult;

	BotDifficulty m_difficulty;
	std::unique_ptr<IBotStrategy> m_botStrategy;

	GameStage m_currentStage;

	int m_pot;
	int m_currentBetRound;
	int m_lastFullRaiseAmount;
	int m_dealerIndex;
	int m_currentPlayerIndex;
	int m_smallBlindPlayerIndex;
	int m_bigBlindPlayerIndex;

	static constexpr int SMALL_BLIND = 1;
	static constexpr int BIG_BLIND = 2;
	static constexpr int INITIAL_CHIPS = 1000;
};