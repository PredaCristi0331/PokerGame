#pragma once
/**
 * @brief Acțiunile disponibile unui jucător în timpul pariurilor.
 */
enum class PlayerAction 
{
	/** Renunță la mâna curentă. */
	Fold,
	/** Rămâne în mână fără să adauge fise, dacă regulile permit. */
	Check,
	/** Egalează pariul curent. */
	Call,
	/** Inițiază un pariu, dacă regulile permit. */
	Bet,
	/** Mărește pariul curent. */
	Raise,
	/** Pariază toate fisele rămase. */
	AllIn
};