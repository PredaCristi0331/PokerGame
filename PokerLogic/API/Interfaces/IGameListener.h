#pragma once

#include "../../Models/Card.h"
#include "../../Enums/PlayerAction.h"
#include "../../Enums/GameStage.h"

#include <vector>
/**
 * @brief Interfață pentru obiectele interesate de evenimentele jocului.
 *
 * Clasele care implementează această interfață pot fi înregistrate prin
 * @ref IGame::addListener(). Notificările descriu schimbări produse în joc,
 * precum acțiuni, tranziții de etapă și actualizări ale potului.
 */
class IGameListener
{
public:
	virtual ~IGameListener() = default;
	/**
	 * @brief Notifică executarea unei acțiuni de către un jucător.
	 * @param playerIndex Indexul jucătorului.
	 * @param action Acțiunea executată.
	 * @param amount Suma asociată acțiunii, conform logicii jocului.
	 */
	virtual void onPlayerAction(
		int playerIndex, 
		PlayerAction action, 
		int amount
	) = 0;
	/** @brief Notifică schimbarea etapei mâinii. */
	virtual void onStageChanged(GameStage stage) = 0;
	/**
	* @brief Notifică distribuirea cărților comune.
	* @param cards Cărțile distribuite în această notificare.
	*/
	virtual void onCommunityCardsDealt(const std::vector<Card>& cards) = 0;
	/** @brief Notifică valoarea actualizată a potului. */
	virtual void onPotUpdated(int pot) = 0;
	/** @brief Notifică schimbarea jucătorului curent. */
	virtual void onCurrentPlayerChanged(int playerIndex) = 0;
	/** @brief Notifică încheierea mâinii. */
	virtual void onHandEnded() = 0;
	/**
	 * @brief Notifică actualizarea fiselor unui jucător.
	 * @param playerIndex Indexul jucătorului.
	 * @param chips Numărul actual de fise.
	 */
	virtual void onPlayerChipsUpdated(int playerIndex, int chips) = 0;
	/** @brief Notifică începutul evaluării showdown-ului. */
	virtual void onShowdown() = 0;
};