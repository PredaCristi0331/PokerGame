#include "PokerTable.h"

#include "../Evaluation/HandEvaluator.h"
#include "../Evaluation/ShowdownResolver.h"
#include "../Factories/BotStrategyFactory.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

PokerTable::PokerTable(const std::string& playerName, BotDifficulty difficulty)
	: m_players{
		Player(playerName, PlayerType::Human, INITIAL_CHIPS),
		Player("Bot 1", PlayerType::Bot, INITIAL_CHIPS),
		Player("Bot 2", PlayerType::Bot, INITIAL_CHIPS),
		Player("Bot 3", PlayerType::Bot, INITIAL_CHIPS),
		Player("Bot 4", PlayerType::Bot, INITIAL_CHIPS)
	},
	m_hasActed{}, m_lastBetLevelWhenActed{},
	m_raiseReopenThreshold{},
	m_difficulty(difficulty),
	m_botStrategy(BotStrategyFactory::createStrategy(difficulty)),
	m_currentStage(GameStage::PreFlop),
	m_pot(0), m_currentBetRound(0), m_lastFullRaiseAmount(BIG_BLIND),
	m_dealerIndex(0), m_currentPlayerIndex(0),
	m_smallBlindPlayerIndex(0), m_bigBlindPlayerIndex(0)
{

}

void PokerTable::startHand()
{
	resetHand();

	if (isGameOver())
		return;

	initializeDeck();
	postBlinds();
	dealPrivateCards();
	setFirstPlayerToAct();

	if (shouldAdvanceStageAutomatically())
		advanceStage();
}

bool PokerTable::processAction(int playerIndex, PlayerAction action, int amount)
{
	return processActionInternal(playerIndex, action, amount);
}

bool PokerTable::processNextBotTurn()
{
	if (m_currentPlayerIndex < 0 ||
		m_currentPlayerIndex >= static_cast<int>(m_players.size()) ||
		m_currentStage == GameStage::Showdown)
	{
		return false;
	}

	Player& player = m_players[m_currentPlayerIndex];

	if (player.getStatus() != PlayerStatus::Active ||
		player.getPlayerType() != PlayerType::Bot ||
		!m_botStrategy)
	{
		return false;
	}

	const auto& privateCards = player.getPrivateCards();

	if (!privateCards.has_value())
		return false;

	int callAmount = m_currentBetRound -
		player.getCurrentBetRound();

	BotDecisionContext context{
		*privateCards,
		m_communityCards,
		m_currentStage,
		callAmount,
		getMinimumRaiseAmount(),
		player.getChips(),
		m_pot,
		getPlayersInHandCount(),
		getPlayersWhoCanActCount(),
		m_currentPlayerIndex,
		m_dealerIndex
	};

	auto [action, amount] = m_botStrategy->decideAction(context);

	if (processActionInternal(m_currentPlayerIndex, action, amount))
		return true;

	PlayerAction fallbackAction = PlayerAction::Check;

	if (callAmount > 0 && player.getChips() <= callAmount)
		fallbackAction = PlayerAction::AllIn;
	else if (callAmount > 0)
		fallbackAction = PlayerAction::Call;

	return processActionInternal(
		m_currentPlayerIndex,
		fallbackAction,
		0
	);
}

int PokerTable::getCurrentPlayerIndex() const
{
	return m_currentPlayerIndex;
}

const std::array<Player, 5>& PokerTable::getPlayers() const
{
	return m_players;
}

const std::vector<Card>& PokerTable::getCommunityCards() const
{
	return m_communityCards;
}

GameStage PokerTable::getCurrentStage() const
{
	return m_currentStage;
}

int PokerTable::getPot() const
{
	return m_pot;
}

int PokerTable::getCurrentBet() const
{
	return m_currentBetRound;
}

int PokerTable::getMinimumRaiseAmount() const
{
	return m_currentBetRound == 0
		? BIG_BLIND
		: m_lastFullRaiseAmount;
}

int PokerTable::getDealerIndex() const
{
	return m_dealerIndex;
}

int PokerTable::getSmallBlindPlayerIndex() const
{
	return m_smallBlindPlayerIndex;
}

int PokerTable::getBigBlindPlayerIndex() const
{
	return m_bigBlindPlayerIndex;
}

const std::optional<ShowdownResult>& PokerTable::getShowdownResult() const
{
	return m_showdownResult;
}

bool PokerTable::isGameOver() const
{
	for (const Player& player : m_players)
	{
		if (player.getPlayerType() == PlayerType::Human &&
			player.getChips() <= 0)
		{
			return true;
		}
	}

	return getPlayersWithChipsCount() < 2;
}

std::vector<GameEvent> PokerTable::takeEvents()
{
	std::vector<GameEvent> events = std::move(m_events);
	m_events.clear();

	return events;
}

bool PokerTable::processActionInternal(int playerIndex, PlayerAction action, int amount)
{
	if (!isActionValid(playerIndex, action, amount))
		return false;

	Player& player = m_players[playerIndex];

	int eventAmount = amount;

	switch (action)
	{
	case PlayerAction::Fold:
		player.setStatus(PlayerStatus::Folded);
		break;
	case PlayerAction::Check:
		break;
	case PlayerAction::Call:
	{
		int callAmount = m_currentBetRound - player.getCurrentBetRound();
		int paidAmount = std::min(callAmount, player.getChips());

		addContribution(playerIndex, paidAmount);

		eventAmount = paidAmount;

		updatePlayerAfterBettingAction(playerIndex);

		break;
	}
	case PlayerAction::Bet:
		addContribution(playerIndex, amount);

		m_currentBetRound = player.getCurrentBetRound();
		m_lastFullRaiseAmount = amount;

		updatePlayerAfterBettingAction(playerIndex);

		resetOtherPlayersActions(playerIndex);

		break;
	case PlayerAction::Raise:
	{
		int callAmount = m_currentBetRound - player.getCurrentBetRound();
		int raiseAmount = callAmount + amount;

		m_lastFullRaiseAmount = amount;
		addContribution(playerIndex, raiseAmount);

		m_currentBetRound = player.getCurrentBetRound();
		eventAmount = m_currentBetRound;

		updatePlayerAfterBettingAction(playerIndex);

		resetOtherPlayersActions(playerIndex);

		break;
	}
	case PlayerAction::AllIn:
	{
		int previousBet = m_currentBetRound;
		int amountToPay = player.getChips();

		eventAmount = amountToPay;

		int newBet = player.getCurrentBetRound() + amountToPay;
		int raiseIncrement = newBet - previousBet;

		addContribution(playerIndex, amountToPay);

		player.setStatus(PlayerStatus::AllIn);

		m_currentBetRound = std::max(m_currentBetRound,
			player.getCurrentBetRound());

		if (raiseIncrement >= m_lastFullRaiseAmount &&
			raiseIncrement > 0)
		{
			m_lastFullRaiseAmount = raiseIncrement;

			resetOtherPlayersActions(playerIndex);
		}

		break;
	}
	default:
		break;
	}

	addEvent(
		GameEventType::PlayerAction,
		playerIndex,
		eventAmount,
		m_currentStage,
		action
	);

	m_hasActed[playerIndex] = true;
	m_lastBetLevelWhenActed[playerIndex] = m_currentBetRound;

	if (getPlayersInHandCount() == 1)
	{
		endHand();
		return true;
	}

	if (isBettingRoundComplete())
	{
		advanceStage();
		return true;
	}

	advanceToNextPlayer();
	return true;
}

void PokerTable::initializeDeck()
{
	m_deck.reset();
	m_deck.shuffle();
}

void PokerTable::dealPrivateCards()
{
	for (Player& player : m_players)
	{
		if (player.m_status == PlayerStatus::Eliminated)
			continue;

		std::array<Card, 2> privateCards{
			m_deck.drawCard(),
			m_deck.drawCard()
		};

		player.setPrivateCards(privateCards);
	}
}

int PokerTable::getCommunityCardsCount(GameStage stage) const
{
	switch (stage)
	{
	case GameStage::PreFlop:
	case GameStage::Showdown:
		return 0;

	case GameStage::Flop:
		return 3;

	case GameStage::Turn:
	case GameStage::River:
		return 1;
	}

	return 0;
}

void PokerTable::dealCommunityCards(GameStage stage)
{
	int cardsToDeal = getCommunityCardsCount(stage);

	if (cardsToDeal == 0)
		return;

	for (int cards = 0; cards < cardsToDeal; cards++)
		m_communityCards.push_back(m_deck.drawCard());

	std::vector<Card> dealtCards(
		m_communityCards.end() - cardsToDeal,
		m_communityCards.end()
	);

	addEvent(
		GameEventType::CommunityCardsDealt,
		-1,
		0,
		stage,
		PlayerAction::Fold,
		dealtCards
	);
}

bool PokerTable::shouldAdvanceStageAutomatically() const
{
	int playersWhoCanAct = getPlayersWhoCanActCount();

	return getPlayersInHandCount() >= 2 &&
		(playersWhoCanAct == 0 ||
			(playersWhoCanAct == 1 &&
				m_currentPlayerIndex != -1 &&
				m_players[m_currentPlayerIndex].getCurrentBetRound()
				== m_currentBetRound));
}

void PokerTable::updatePlayerAfterBettingAction(int playerIndex)
{
	Player& player = m_players[playerIndex];

	if (player.getChips() == 0)
		player.setStatus(PlayerStatus::AllIn);

	m_raiseReopenThreshold[playerIndex] = m_lastFullRaiseAmount;
}

void PokerTable::addContribution(int playerIndex, int amount)
{
	Player& player = m_players[playerIndex];

	player.deductChips(amount);
	m_pot += amount;
	player.m_currentBetRound += amount;
	player.m_totalContributionHand += amount;

	addEvent(
		GameEventType::PlayerChipsUpdated,
		playerIndex,
		player.getChips()
	);

	addEvent(
		GameEventType::PotUpdated,
		-1,
		m_pot
	);
}

void PokerTable::resetOtherPlayersActions(int playerIndex)
{
	for (int i = 0; i < static_cast<int>(m_players.size()); i++)
	{
		if (i != playerIndex &&
			m_players[i].getStatus() == PlayerStatus::Active)
		{
			m_hasActed[i] = false;
		}
	}
}

void PokerTable::resetBettingRoundState()
{
	std::fill(m_hasActed.begin(), m_hasActed.end(), false);

	std::fill(m_lastBetLevelWhenActed.begin(),
		m_lastBetLevelWhenActed.end(), 0);

	std::fill(m_raiseReopenThreshold.begin(),
		m_raiseReopenThreshold.end(), 0);
}

void PokerTable::validatePlayersHavePrivateCards() const
{
	for (const Player& player : m_players)
	{
		if (player.getStatus() == PlayerStatus::Active ||
			player.getStatus() == PlayerStatus::AllIn)
		{
			if (!player.getPrivateCards().has_value())
				throw std::logic_error("Player in hand has no private cards");
		}
	}
}

std::vector<int> PokerTable::getContributionLevels() const
{
	std::vector<int> contributionLevels;

	for (const Player& player : m_players)
	{
		int contribution = player.getTotalContributionHand();

		if (contribution > 0)
			contributionLevels.push_back(contribution);
	}

	std::sort(contributionLevels.begin(), contributionLevels.end());

	contributionLevels.erase(
		std::unique(contributionLevels.begin(), contributionLevels.end()),
		contributionLevels.end()
	);

	return contributionLevels;
}

std::vector<int> PokerTable::getEligiblePlayers(int contributionLevel) const
{
	std::vector<int> eligiblePlayers;

	for (int i = 0; i < static_cast<int>(m_players.size()); i++)
	{
		if (m_players[i].getTotalContributionHand() >= contributionLevel &&
			m_players[i].getStatus() != PlayerStatus::Folded)
		{
			eligiblePlayers.push_back(i);
		}
	}

	return eligiblePlayers;
}

std::vector<Pot> PokerTable::buildPots(
	const std::vector<int>& contributionLevels,
	int& totalRefunded)
{
	std::vector<Pot> pots;
	int previousLevel = 0;

	for (int level : contributionLevels)
	{
		int contributionAmount = level - previousLevel;
		int contributingPlayers = 0;

		for (const Player& player : m_players)
		{
			if (player.getTotalContributionHand() >= level)
				contributingPlayers++;
		}

		int potAmount = contributionAmount * contributingPlayers;

		if (contributingPlayers > 1)
		{
			Pot pot;
			pot.amount = potAmount;

			pot.eligiblePlayers = getEligiblePlayers(level);

			pots.push_back(pot);
		}

		if (contributingPlayers == 1)
		{
			bool refunded = false;

			for (int i = 0; i < static_cast<int>(m_players.size()); i++)
			{
				Player& player = m_players[i];

				if (player.getTotalContributionHand() >= level)
				{
					player.addChips(contributionAmount);
					player.m_totalContributionHand -= contributionAmount;
					m_pot -= contributionAmount;
					totalRefunded += contributionAmount;

					addEvent(
						GameEventType::PlayerChipsUpdated,
						i,
						player.getChips()
					);

					addEvent(
						GameEventType::PotUpdated,
						-1,
						m_pot
					);

					refunded = true;
					break;
				}
			}

			if (!refunded)
				throw std::logic_error("Uncalled contribution has no owner");
		}

		previousLevel = level;
	}

	return pots;
}

void PokerTable::validatePots(const std::vector<Pot>& pots) const
{
	for (const Pot& pot : pots)
	{
		if (pot.eligiblePlayers.empty())
			throw std::logic_error("Pot has no eligible players");
	}
}

void PokerTable::distributeRemainder(
	const std::vector<int>& winners,
	int remainder,
	int& totalDistributed)
{
	int currentIndex = m_dealerIndex;

	while (remainder > 0)
	{
		currentIndex = (currentIndex + 1) % static_cast<int>(m_players.size());

		if (std::find(winners.begin(), winners.end(), currentIndex)
			!= winners.end())
		{
			m_players[currentIndex].addChips(1);
			totalDistributed++;
			remainder--;

			addEvent(
				GameEventType::PlayerChipsUpdated,
				currentIndex,
				m_players[currentIndex].getChips()
			);
		}
	}
}

void PokerTable::distributeSinglePot(
	const Pot& pot,
	int& totalDistributed,
	const std::vector<ShowdownPlayerResult>& evaluatedPlayers)
{
	std::vector<int> winners =
		ShowdownResolver::determineWinners(pot, evaluatedPlayers);

	//Store the result of this pot for the UI.
	m_showdownResult->pots.push_back({
		pot.amount,
		winners
		});

	int share = pot.amount / static_cast<int>(winners.size());
	int remainder = pot.amount % static_cast<int>(winners.size());

	for (int winnerIndex : winners)
	{
		m_players[winnerIndex].addChips(share);
		totalDistributed += share;

		addEvent(
			GameEventType::PlayerChipsUpdated,
			winnerIndex,
			m_players[winnerIndex].getChips()
		);
	}

	distributeRemainder(winners, remainder, totalDistributed);
}

bool PokerTable::isRaiseReopened(int playerIndex) const
{
	return !m_hasActed[playerIndex] ||
		(m_currentBetRound - m_lastBetLevelWhenActed[playerIndex]
			>= m_raiseReopenThreshold[playerIndex]);
}

bool PokerTable::isActionValid(int playerIndex, PlayerAction action, int amount) const
{
	if (playerIndex < 0 || playerIndex >= static_cast<int>(m_players.size()))
		return false;

	if (playerIndex != m_currentPlayerIndex)
		return false;

	if (m_players[playerIndex].getStatus() != PlayerStatus::Active)
		return false;

	switch (action)
	{
	case PlayerAction::Fold:
		return true;
	case PlayerAction::Check:
		return m_players[playerIndex].getCurrentBetRound() == m_currentBetRound;
	case PlayerAction::Call:
		return m_players[playerIndex].getCurrentBetRound() < m_currentBetRound;
	case PlayerAction::Bet:
		return getPlayersWhoCanActCount() > 1 &&
			m_currentStage != GameStage::PreFlop &&
			m_currentBetRound == 0 &&
			amount >= BIG_BLIND &&
			amount <= m_players[playerIndex].getChips();
	case PlayerAction::Raise:
	{
		return getPlayersWhoCanActCount() > 1 &&
			m_currentBetRound > 0 &&
			m_players[playerIndex].getCurrentBetRound() <= m_currentBetRound &&
			isRaiseReopened(playerIndex) &&
			amount >= m_lastFullRaiseAmount &&
			amount + (m_currentBetRound - m_players[playerIndex].getCurrentBetRound())
			<= m_players[playerIndex].getChips();
	}
	case PlayerAction::AllIn:
	{
		if (m_players[playerIndex].getChips() <= 0)
			return false;

		if (getPlayersWhoCanActCount() <= 1)
		{
			int allInBet = m_players[playerIndex].getCurrentBetRound()
				+ m_players[playerIndex].getChips();

			return allInBet <= m_currentBetRound;
		}

		return true;
	}
	default:
		return false;
	}
}

bool PokerTable::hasPlayerCompletedBetting(int playerIndex) const
{
	const Player& player = m_players[playerIndex];

	if (player.getStatus() != PlayerStatus::Active)
		return true;

	return m_hasActed[playerIndex] &&
		player.getCurrentBetRound() == m_currentBetRound;
}

bool PokerTable::isBettingRoundComplete() const
{
	if (getPlayersInHandCount() == 1)
		return true;

	if (getPlayersWhoCanActCount() == 0)
		return true;

	for (int i = 0; i < static_cast<int>(m_players.size()); i++)
	{
		if (!hasPlayerCompletedBetting(i))
			return false;
	}

	return true;
}

void PokerTable::resetForNewBettingRound()
{
	m_currentBetRound = 0;
	m_lastFullRaiseAmount = BIG_BLIND;

	for (Player& player : m_players)
		player.resetCurrentBetRound();

	resetBettingRoundState();
}

void PokerTable::advanceStage()
{
	switch (m_currentStage)
	{
	case GameStage::PreFlop:
		m_currentStage = GameStage::Flop;
		break;
	case GameStage::Flop:
		m_currentStage = GameStage::Turn;
		break;
	case GameStage::Turn:
		m_currentStage = GameStage::River;
		break;
	case GameStage::River:
		m_currentStage = GameStage::Showdown;
		break;
	case GameStage::Showdown:
		break;
	}

	addEvent(
		GameEventType::StageChanged,
		-1,
		0,
		m_currentStage
	);

	if (m_currentStage == GameStage::Showdown)
	{
		addEvent(GameEventType::Showdown);
		endHand();
		return;
	}

	resetForNewBettingRound();

	dealCommunityCards(m_currentStage);
	setFirstPlayerToAct();

	if (getPlayersInHandCount() >= 2 &&
		getPlayersWhoCanActCount() <= 1)
	{
		advanceStage();
	}
}

void PokerTable::awardPotToLastPlayer()
{
	for (int i = 0; i < static_cast<int>(m_players.size()); i++)
	{
		if (m_players[i].getStatus() == PlayerStatus::Active ||
			m_players[i].getStatus() == PlayerStatus::AllIn)
		{
			m_players[i].addChips(m_pot);
			m_pot = 0;

			addEvent(
				GameEventType::PlayerChipsUpdated,
				i,
				m_players[i].getChips()
			);

			addEvent(
				GameEventType::PotUpdated,
				-1,
				m_pot
			);

			break;
		}
	}
}

void PokerTable::endHand()
{
	if (getPlayersInHandCount() == 1)
		awardPotToLastPlayer();
	else
		distributePot();

	moveDealerButton();

	addEvent(GameEventType::HandEnded);
}

void PokerTable::resetPlayersForNewHand()
{
	for (Player& player : m_players)
	{
		player.m_privateCards.reset();
		player.m_currentBetRound = 0;
		player.m_totalContributionHand = 0;
		player.m_status = (player.m_chips > 0)
			? PlayerStatus::Active : PlayerStatus::Eliminated;
	}
}

void PokerTable::resetHand()
{
	m_pot = 0;
	m_currentBetRound = 0;
	m_lastFullRaiseAmount = BIG_BLIND;
	m_communityCards.clear();
	m_currentStage = GameStage::PreFlop;

	m_showdownResult.reset();

	resetBettingRoundState();
	resetPlayersForNewHand();
}

void PokerTable::distributePot()
{
	int initialPot = m_pot;
	int totalRefunded = 0;
	int totalDistributed = 0;

	validatePlayersHavePrivateCards();

	std::vector<int> contributionLevels = getContributionLevels();

	std::vector<Pot> pots = buildPots(contributionLevels, totalRefunded);

	validatePots(pots);

	//Evaluate all eligible players only once.
	std::vector<ShowdownPlayerResult> evaluatedPlayers =
		ShowdownResolver::evaluatePlayers(
			m_players,
			pots,
			m_communityCards
		);

	//Store the evaluated hands for the UI.
	m_showdownResult.emplace();
	m_showdownResult->players = evaluatedPlayers;

	for (const Pot& pot : pots)
	{
		distributeSinglePot(pot, totalDistributed, evaluatedPlayers);
	}

	if (totalRefunded + totalDistributed != initialPot)
		throw std::logic_error("Chip conservation error");

	m_pot = 0;

	addEvent(
		GameEventType::PotUpdated,
		-1,
		m_pot
	);
}

void PokerTable::moveDealerButton()
{
	int numberOfPlayers = static_cast<int>(m_players.size());

	m_dealerIndex = getNextActivePlayer(
		(m_dealerIndex + 1) % numberOfPlayers
	);
}

void PokerTable::postBlind(int playerIndex, int blindAmount)
{
	Player& player = m_players[playerIndex];

	int amount = std::min(blindAmount, player.m_chips);

	addContribution(playerIndex, amount);

	if (player.m_chips == 0)
	{
		player.m_status = PlayerStatus::AllIn;
	}
}

void PokerTable::determineBlindPositions(int playersWithChips, int numberOfPlayers)
{
	if (playersWithChips == 2)
	{
		m_smallBlindPlayerIndex = getNextActivePlayer(
			m_dealerIndex % numberOfPlayers
		);

		m_bigBlindPlayerIndex = getNextActivePlayer(
			(m_smallBlindPlayerIndex + 1) % numberOfPlayers
		);
	}
	else
	{
		m_smallBlindPlayerIndex = getNextActivePlayer(
			(m_dealerIndex + 1) % numberOfPlayers
		);

		m_bigBlindPlayerIndex = getNextActivePlayer(
			(m_smallBlindPlayerIndex + 1) % numberOfPlayers
		);
	}
}

void PokerTable::postBlinds()
{
	int playersWithChips = getPlayersWithChipsCount();
	int numberOfPlayers = static_cast<int>(m_players.size());

	determineBlindPositions(playersWithChips, numberOfPlayers);

	postBlind(m_smallBlindPlayerIndex, SMALL_BLIND);
	postBlind(m_bigBlindPlayerIndex, BIG_BLIND);

	m_currentBetRound = std::max(
		m_players[m_smallBlindPlayerIndex].m_currentBetRound,
		m_players[m_bigBlindPlayerIndex].m_currentBetRound
	);
}

void PokerTable::setFirstPlayerToAct()
{
	if (m_currentStage == GameStage::Showdown)
	{
		m_currentPlayerIndex = -1;

		addEvent(
			GameEventType::CurrentPlayerChanged,
			m_currentPlayerIndex
		);

		return;
	}

	int numberOfPlayers = static_cast<int>(m_players.size());

	if (getPlayersWhoCanActCount() == 0)
	{
		m_currentPlayerIndex = -1;

		addEvent(
			GameEventType::CurrentPlayerChanged,
			m_currentPlayerIndex
		);

		return;
	}

	if (m_currentStage == GameStage::PreFlop)
	{
		if (getPlayersInHandCount() == 2)
		{
			m_currentPlayerIndex = getNextPlayerWhoCanAct(
				m_smallBlindPlayerIndex);
		}
		else
		{
			m_currentPlayerIndex = getNextPlayerWhoCanAct(
				(m_bigBlindPlayerIndex + 1) % numberOfPlayers);
		}
	}
	else
	{
		m_currentPlayerIndex = getNextPlayerWhoCanAct(
			(m_dealerIndex + 1) % numberOfPlayers);
	}

	addEvent(
		GameEventType::CurrentPlayerChanged,
		m_currentPlayerIndex
	);
}

void PokerTable::advanceToNextPlayer()
{
	int nextPlayerIndex = (m_currentPlayerIndex + 1) % m_players.size();
	m_currentPlayerIndex = getNextPlayerWhoCanAct(nextPlayerIndex);

	addEvent(
		GameEventType::CurrentPlayerChanged,
		m_currentPlayerIndex
	);
}

int PokerTable::getNextActivePlayer(int playerIndex) const
{
	int numberOfPlayers = static_cast<int>(m_players.size());

	while (m_players[playerIndex].m_status == PlayerStatus::Eliminated ||
		m_players[playerIndex].m_chips <= 0)
	{
		playerIndex = (playerIndex + 1) % numberOfPlayers;
	}

	return playerIndex;
}

int PokerTable::getNextPlayerWhoCanAct(int playerIndex) const
{
	if (getPlayersWhoCanActCount() == 0)
		return -1;

	int numberOfPlayers = static_cast<int>(m_players.size());

	while (m_players[playerIndex].getStatus() != PlayerStatus::Active)
	{
		playerIndex = (playerIndex + 1) % numberOfPlayers;
	}

	return playerIndex;
}

int PokerTable::getPlayersInHandCount() const
{
	int count = 0;

	for (const Player& player : m_players)
	{
		if (player.getStatus() == PlayerStatus::Active ||
			player.getStatus() == PlayerStatus::AllIn)
		{
			count++;
		}
	}

	return count;
}

int PokerTable::getPlayersWhoCanActCount() const
{
	int count = 0;

	for (const Player& player : m_players)
	{
		if (player.getStatus() == PlayerStatus::Active)
			count++;
	}

	return count;
}

int PokerTable::getPlayersWithChipsCount() const
{
	int count = 0;

	for (const Player& player : m_players)
	{
		if (player.getChips() > 0)
			count++;
	}

	return count;
}

void PokerTable::addEvent(
	GameEventType type,
	int playerIndex,
	int amount,
	GameStage stage,
	PlayerAction action,
	const std::vector<Card>& cards)
{
	m_events.push_back({
		type,
		playerIndex,
		amount,
		stage,
		action,
		cards
		});
}