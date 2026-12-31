#pragma once
/**
 * @brief Etapele unei mâini de Texas Hold'em.
 */
enum class GameStage
{
	/**
	 * @brief Etapa pre-flop, înainte de distribuirea cărților comune.
	 */
	PreFlop,
	/**
	 * @brief Etapa flop, după distribuirea primelor trei cărți comune.
	 */
	Flop,
	/**
	 * @brief Etapa turn, după distribuirea a patra carte comună.
	 */
	Turn,
	/**
	 * @brief Etapa river, după distribuirea a cincea carte comună.
	 */
	River,
	/**
	 * @brief Etapa showdown, la finalul mâinii.
	 */
	Showdown
};