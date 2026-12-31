#pragma once
/** @brief Starea unui jucător în partida curentă. */
enum class PlayerStatus
{
	Active,
	Folded,
	AllIn,
	Eliminated
};