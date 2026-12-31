#pragma once

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../../Enums/BotDifficulty.h"
#include "../../Enums/GameStage.h"
#include "../../Enums/PlayerAction.h"
#include "../../Enums/PlayerStatus.h"
#include "../../Enums/PlayerType.h"
#include "../../Evaluation/ShowdownResult.h"
#include "../../Models/Card.h"
#include "IGameListener.h"
/**
 * @brief Informațiile despre un jucător expuse prin API-ul jocului.
 */
struct PlayerInfo
{
	std::string name; ///< Numele afișat al jucătorului.
	int chips;///< Fisele disponibile.
	PlayerStatus status;///< Starea jucătorului în mâna curentă.
	PlayerType type;///< Participant uman sau bot.
};
/**
 * @brief Interfața publică pentru controlul și interogarea unei partide de Poker.
 *
 * UI-ul comunică cu logica jocului prin această interfață, fără să depindă
 * direct de implementarea internă @ref Game sau @ref PokerTable.
 * Evenimentele jocului sunt transmise listener-elor înregistrate prin
 * @ref IGameListener.
 *
 * @see IGameListener
 * @see PlayerInfo
 */
class IGame
{
public:
	virtual ~IGame() = default;
	/**
	* @brief Creează o partidă nouă.
	* @param playerName Numele jucătorului uman.
	* @param difficulty Dificultatea folosită pentru strategiile boturilor.
	* @return Un pointer către jocul creat.
	*/
	static std::unique_ptr<IGame> createGame(
		const std::string& playerName,
		BotDifficulty difficulty
	);

	/**
	* @brief Înregistrează un listener pentru evenimentele jocului.
	*
	* Un listener înregistrat primește notificări până când este eliminat.
	* În implementarea actuală, pointerii nuli și înregistrările duplicate
	* sunt ignorați.
	*
	* @param listener Listener-ul care trebuie înregistrat.
	* @see removeListener()
	*/

	virtual void addListener(IGameListener* listener) = 0;

	/**
	 * @brief Elimină un listener înregistrat.
	 * @param listener Listener-ul care nu trebuie să mai primească evenimente.
	 */


	virtual void removeListener(IGameListener* listener) = 0;

	/**
	 * @brief Începe o mână nouă și inițializează starea acesteia.
	 */


	virtual void startHand() = 0;

	/**
	 * @brief Cere jocului să proceseze acțiunea jucătorului curent.
	 * @param action Acțiunea solicitată.
	 * @param amount Suma asociată acțiunii, dacă este necesară.
	 *
	 * Pentru Bet și Raise, suma trebuie interpretată conform regulilor
	 * validate de logica jocului. Acțiunile nevalide nu trebuie considerate
	 * executate.
	 */

	virtual void performAction(PlayerAction action, int amount = 0) = 0;
	/**
	 * @brief Procesează o tură a botului, dacă jucătorul curent este bot.
	 *
	 * Botul alege acțiunea prin strategia configurată pentru joc.
	 */

	virtual void playNextBotTurn() = 0;
	/**
	* @brief Obține informațiile publice despre jucători.
	* @return Lista jucătorilor, inclusiv numele, fisele, starea și tipul lor.
	*/
	virtual std::vector<PlayerInfo> getPlayers() const = 0;
	/**
	 * @brief Obține cărțile comune afișate pe masă.
	 * @return Cărțile comune distribuite până în acel moment.
	 */
	virtual std::vector<Card> getCommunityCards() const = 0;
	/**
	 * @brief Obține cărțile private ale jucătorului uman.
	 * @return Cărțile private sau std::nullopt dacă nu sunt disponibile.
	 */
	virtual std::optional<std::array<Card, 2>> getHumanPlayerCards() const = 0;
	/**
	* @brief Obține rezultatul showdown-ului, dacă acesta a avut loc.
	* @return Referință la rezultat sau la un std::optional gol.
	*/
	virtual const std::optional<ShowdownResult>& getShowdownResult() const = 0;
	/**
	 * @brief Obține suma pariată de jucătorul uman în runda curentă.
	 */
	virtual int getHumanPlayerCurrentBetRound() const = 0;
	/**
	 * @brief Obține suma minimă necesară pentru un raise valid.
	 */
	virtual int getMinimumRaiseAmount() const = 0;
	/** @brief Obține etapa curentă a mâinii. */
	virtual GameStage getCurrentStage() const = 0;
	/** @brief Obține suma aflată momentan în pot. */
	virtual int getPot() const = 0;
	/** @brief Obține indexul jucătorului care trebuie să acționeze. */
	virtual int getCurrentPlayerIndex() const = 0;
	/** @brief Obține valoarea curentă a pariului pentru runda de betting. */
	virtual int getCurrentBet() const = 0;
	/** @brief Obține indexul dealerului. */
	virtual int getDealerIndex() const = 0;

	/** @brief Obține indexul jucătorului care a plătit small blind-ul. */
	virtual int getSmallBlindPlayerIndex() const = 0;
	/** @brief Obține indexul jucătorului care a plătit big blind-ul. */
	virtual int getBigBlindPlayerIndex() const = 0;
	/** @brief Verifică dacă partida nu mai poate continua. */
	virtual bool isGameOver() const = 0;
};