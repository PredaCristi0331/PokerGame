#pragma once
/** @brief Clasamentul unei mâini de Poker, de la cea mai slabă la cea mai puternică. */
enum class HandRank
{
	HighCard = 1,
	OnePair,
	TwoPair,
	ThreeOfAKind,
	Straight,
	Flush,
	FullHouse,
	FourOfAKind,
	StraightFlush,
	RoyalFlush
};