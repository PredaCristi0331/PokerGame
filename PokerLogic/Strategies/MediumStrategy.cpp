#include "MediumStrategy.h"

#include "../Evaluation/HandEvaluator.h"

#include <algorithm>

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

	double evaluatePreFlop(const BotDecisionContext& context)
	{
		const int r0 = static_cast<int>(context.privateCards[0].getRank());
		const int r1 = static_cast<int>(context.privateCards[1].getRank());
		const bool suited =
			context.privateCards[0].getSuit() == context.privateCards[1].getSuit();

		const int highRank = std::max(r0, r1);
		const int lowRank = std::min(r0, r1);
		const bool isPair = (r0 == r1);

		double score = (static_cast<double>(highRank) / 14.0) * 0.55 +
			(static_cast<double>(lowRank) / 14.0) * 0.25;

		if (isPair)
			score += 0.25;
		if (suited)
			score += 0.08;
		if (highRank - lowRank <= 2)
			score += 0.05;

		return std::clamp(score, 0.0, 1.0);
	}

	double evaluatePostFlop(const BotDecisionContext& context)
	{
		const HandResult result = HandEvaluator::evaluateCurrentHand(
			context.privateCards,
			context.communityCards
		);

		switch (result.rank)
		{
		case HandRank::RoyalFlush:
		case HandRank::StraightFlush:
		case HandRank::FourOfAKind:
		case HandRank::FullHouse:
			return 0.95;
		case HandRank::Flush:
		case HandRank::Straight:
			return 0.80;
		case HandRank::ThreeOfAKind:
			return 0.68;
		case HandRank::TwoPair:
			return 0.56;
		case HandRank::OnePair:
			return 0.42;
		default:
			return 0.18;
		}
	}
}

std::pair<PlayerAction, int> MediumStrategy::decideAction(
	const BotDecisionContext& context
) const
{
	const double strength = (context.stage == GameStage::PreFlop)
		? evaluatePreFlop(context)
		: evaluatePostFlop(context);

	const double potOdds = calculatePotOdds(context);

	if (context.callAmount <= 0)
	{
		if (strength >= 0.65 && context.playersWhoCanAct > 1)
		{
			const int betAmount = std::clamp(
				static_cast<int>(context.potSize * 0.45),
				context.minimumRaiseAmount,
				context.playerChips
			);

			if (betAmount >= context.minimumRaiseAmount)
				return { PlayerAction::Bet, betAmount };
		}

		return { PlayerAction::Check, 0 };
	}

	if (strength >= 0.82 && context.playersWhoCanAct > 1)
	{
		const int raiseAmount = std::max(
			context.minimumRaiseAmount,
			static_cast<int>(context.potSize * 0.45)
		);

		if (context.callAmount + raiseAmount <= context.playerChips)
			return { PlayerAction::Raise, raiseAmount };
	}

	const double maxAllowedOdds =
		(strength >= 0.65) ? 0.40 :
		(strength >= 0.40) ? 0.25 : 0.12;

	if (potOdds <= maxAllowedOdds)
	{
		if (context.playerChips <= context.callAmount)
			return { PlayerAction::AllIn, 0 };

		return { PlayerAction::Call, 0 };
	}

	return { PlayerAction::Fold, 0 };
}