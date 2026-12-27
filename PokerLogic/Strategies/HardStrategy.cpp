#include "HardStrategy.h"

#include "../Evaluation/HandEvaluator.h"

#include <algorithm>
#include <cstdint>

namespace
{
	double calculatePotOdds(const BotDecisionContext& context)
	{
		if (context.callAmount <= 0 || context.playerChips <= 0)
			return 0.0;

		const double potSize = static_cast<double>(context.potSize);
		const double effectiveCall = static_cast<double>(
			std::min(context.callAmount, context.playerChips)
			);

		return effectiveCall / (potSize + effectiveCall);
	}

	bool hasFlushDraw(const BotDecisionContext& context)
	{
		if (context.stage == GameStage::River)
			return false;

		int suitCounts[4]{ 0, 0, 0, 0 };

		auto countSuit = [&suitCounts](CardSuit suit)
			{
				const int idx = static_cast<int>(suit);
				if (idx >= 0 && idx < 4)
					++suitCounts[idx];
			};

		countSuit(context.privateCards[0].getSuit());
		countSuit(context.privateCards[1].getSuit());
		for (const Card& card : context.communityCards)
			countSuit(card.getSuit());

		return std::any_of(
			std::begin(suitCounts),
			std::end(suitCounts),
			[](int count) { return count == 4; }
		);
	}

	bool shouldBluffInPosition(const BotDecisionContext& context)
	{
		if (context.stage == GameStage::PreFlop)
			return false;
		if (context.callAmount > 0)
			return false;
		if (context.playerIndex != context.dealerIndex)
			return false;
		if (context.playersWhoCanAct > 2)
			return false;
		if (context.potSize <= 0 || context.playerChips < context.minimumRaiseAmount)
			return false;

		// Hash mic pe context pentru un bluff ~12% fără stare globală
		std::uint32_t h = 2166136261u;
		auto mix = [&h](std::uint32_t v)
			{
				h ^= v;
				h *= 16777619u;
			};
		mix(static_cast<std::uint32_t>(context.potSize));
		mix(static_cast<std::uint32_t>(context.playerIndex));
		mix(static_cast<std::uint32_t>(context.dealerIndex));
		mix(static_cast<std::uint32_t>(context.communityCards.size()));
		mix(static_cast<std::uint32_t>(context.privateCards[0].getRank()));
		mix(static_cast<std::uint32_t>(context.privateCards[1].getRank()));

		return (h % 100u) < 12u;
	}

	double evaluatePreFlop(const BotDecisionContext& context)
	{
		const int r0 = static_cast<int>(context.privateCards[0].getRank());
		const int r1 = static_cast<int>(context.privateCards[1].getRank());
		const bool suited =
			context.privateCards[0].getSuit() == context.privateCards[1].getSuit();

		const int highRank = std::max(r0, r1);
		const int lowRank = std::min(r0, r1);
		const bool isPair = (r0 == r1);

		double score = (static_cast<double>(highRank) / 14.0) * 0.50 +
			(static_cast<double>(lowRank) / 14.0) * 0.25;

		if (isPair)
			score += (highRank >= 10) ? 0.35 : 0.22;
		if (suited)
			score += 0.10;
		if (highRank - lowRank <= 2 && lowRank >= 6)
			score += 0.08;

		if (context.playersInHand <= 3)
			score += 0.06;

		return std::clamp(score, 0.0, 1.0);
	}

	double evaluatePostFlop(const BotDecisionContext& context)
	{
		const HandResult result = HandEvaluator::evaluateCurrentHand(
			context.privateCards,
			context.communityCards
		);

		double base = 0.0;
		switch (result.rank)
		{
		case HandRank::RoyalFlush:
		case HandRank::StraightFlush:
		case HandRank::FourOfAKind:
			base = 0.98;
			break;
		case HandRank::FullHouse:
			base = 0.90;
			break;
		case HandRank::Flush:
			base = 0.80;
			break;
		case HandRank::Straight:
			base = 0.72;
			break;
		case HandRank::ThreeOfAKind:
			base = 0.62;
			break;
		case HandRank::TwoPair:
			base = 0.52;
			break;
		case HandRank::OnePair:
			base = 0.38;
			break;
		default:
			base = 0.14;
			break;
		}

		if (hasFlushDraw(context) && base < 0.65)
			base = std::max(base, 0.48);

		return std::clamp(base, 0.0, 1.0);
	}
}

std::pair<PlayerAction, int> HardStrategy::decideAction(
	const BotDecisionContext& context
) const
{
	const double strength = (context.stage == GameStage::PreFlop)
		? evaluatePreFlop(context)
		: evaluatePostFlop(context);

	const double potOdds = calculatePotOdds(context);
	const bool inPosition = (context.playerIndex == context.dealerIndex);

	if (context.callAmount <= 0)
	{
		const double betThreshold = inPosition ? 0.44 : 0.55;
		if (strength >= betThreshold && context.playersWhoCanAct > 1)
		{
			const double sizing = (strength >= 0.80) ? 0.70 : 0.45;
			const int betAmount = std::clamp(
				static_cast<int>(context.potSize * sizing),
				context.minimumRaiseAmount,
				context.playerChips
			);

			if (betAmount >= context.minimumRaiseAmount)
				return { PlayerAction::Bet, betAmount };
		}

		if (shouldBluffInPosition(context))
		{
			const int bluffAmount = std::clamp(
				static_cast<int>(context.potSize * 0.40),
				context.minimumRaiseAmount,
				context.playerChips
			);
			if (bluffAmount >= context.minimumRaiseAmount)
				return { PlayerAction::Bet, bluffAmount };
		}

		return { PlayerAction::Check, 0 };
	}

	if (strength >= 0.85 && context.playersWhoCanAct > 1)
	{
		const int raiseAmount = std::max(
			context.minimumRaiseAmount,
			static_cast<int>(context.potSize * 0.60)
		);

		if (context.callAmount + raiseAmount <= context.playerChips)
			return { PlayerAction::Raise, raiseAmount };
	}

	const double maxAllowedOdds =
		(strength >= 0.70) ? 0.50 :
		(strength >= 0.48) ? 0.34 : 0.16;

	if (potOdds <= maxAllowedOdds)
	{
		if (context.playerChips <= context.callAmount)
			return { PlayerAction::AllIn, 0 };

		return { PlayerAction::Call, 0 };
	}

	return { PlayerAction::Fold, 0 };
}