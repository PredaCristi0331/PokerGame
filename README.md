# Poker Game

Joc Texas Hold’em realizat în C++. Soluția separă logica jocului, interfața grafică și testele în proiecte Visual Studio distincte.

## Cuprins

- [Funcționalități](#funcționalități)
- [Arhitectură](#arhitectură)
- [Design patterns](#design-patterns)
- [Cerințe](#cerințe)
- [Configurare și rulare](#configurare-și-rulare)
- [Teste](#teste)
- [Documentație Doxygen](#documentație-doxygen)
- [Structura proiectului](#structura-proiectului)
- [Echipa](#echipa)


## Funcționalități

- Desfășurarea unei mâini de poker Texas Hold’em.
- Acțiuni de joc: Fold, Check/Call, Raise și All-in.
- Gestionarea rundelor de pariere și a etapelor Pre-Flop, Flop, Turn și River.
- Evaluarea mâinilor și determinarea câștigătorilor.
- Jucători controlați de calculator, cu dificultățile implementate: Easy, Medium și Hard.
- Interfață grafică pentru configurarea și desfășurarea jocului.
- Persistența datelor prin SQLite, acolo unde este folosită de versiunea curentă.


## Arhitectură

Soluția este alcătuită din trei proiecte:

| Proiect | Responsabilitate |
|---|---|
| `PokerLogic` | Regulile jocului, starea mesei, strategiile botului, evaluarea mâinilor și API-ul public. |
| `PokerUI` | Interfața grafică și transmiterea acțiunilor utilizatorului către logica jocului. |
| `PokerTests` | Teste unitare pentru logica jocului, folosind GoogleTest și GoogleMock. |

`PokerUI` comunică cu `PokerLogic` prin API-ul public. Interfața gestionează afișarea și inputul utilizatorului; regulile jocului rămân în `PokerLogic`.

### API public

API-ul logicii definește contractul folosit de celelalte componente. Acesta include interfețele, enum-urile și operațiile publice necesare pentru interacțiunea cu jocul.

Interfețele și tipurile exacte trebuie consultate în proiectul `PokerLogic`, în directorul API.

## Design patterns

### Observer

Observer este folosit pentru notificarea componentelor interesate despre evenimentele jocului. Logica transmite notificări prin interfața `IGameListener`, iar UI-ul le folosește pentru a actualiza afișarea fără să depindă de detaliile interne ale mesei.

### Strategy

Strategy permite schimbarea comportamentului botului fără modificarea logicii principale a mesei. `PokerTable` folosește interfața `IBotStrategy`, iar strategia concretă este selectată în funcție de dificultate prin `BotStrategyFactory`. Decizia botului este calculată folosind contextul furnizat prin `BotDecisionContext`.

## Cerințe

- Windows.
- Visual Studio cu workload-ul pentru dezvoltare desktop C++.
- Compilator MSVC și platforma/configurația folosită de soluție, de exemplu `Debug | x64`.
- Qt, dacă este necesar pentru proiectul `PokerUI`: `<versiunea Qt folosită>`.
- GoogleTest și GoogleMock, conform versiunilor și configurării din soluție.
- SQLite, dacă este inclusă în versiunea curentă.

Folosiți versiuni compatibile de GoogleTest și GoogleMock și evitați amestecarea headerelor sau bibliotecilor din instalări diferite.

## Configurare și rulare

1. Clonați repository-ul:

   ```bash
   git clone <URL-ul-repository-ului>
   ```

2. Deschideți soluția `<numele-soluției>.sln` în Visual Studio.
3. Restaurați pachetele și dependențele soluției, dacă este necesar.
4. Selectați configurația și platforma folosite de proiect, de exemplu `Debug | x64`.
5. Compilați soluția folosind **Build → Build Solution**.
6. Setați `PokerUI` ca proiect de pornire și rulați aplicația.

Dacă proiectul necesită configurări suplimentare pentru Qt, SQLite sau resurse grafice, adăugați aici pașii necesari și căile folosite.

## Teste

Testele se află în proiectul `PokerTests` și verifică logica aplicației, inclusiv:

- evaluarea mâinilor de poker;
- validarea acțiunilor jucătorilor;
- evoluția rundelor și etapelor jocului;
- funcționarea strategiilor botului;
- notificările Observer.

Pentru rularea testelor din Visual Studio:

1. Compilați `PokerTests`.
2. Deschideți **Test → Test Explorer**.
3. Selectați **Run All Tests**.


## Documentație Doxygen

API-ul public este documentat cu Doxygen. Fișierul de configurare este `Doxyfile`.

Pentru generarea documentației, rulați din directorul proiectului:

```bash
doxygen Doxyfile
```

Documentația HTML este generată în directorul configurat în `Doxyfile`. Deschideți fișierul `index.html` din acel director într-un browser.

Documentația se concentrează pe API-ul public: interfețe, enum-uri și operațiile puse la dispoziția celorlalte componente.

Diagrama de activitate prezintă fluxul unei mâini de poker, iar diagrama de secvență descrie colaborarea componentelor în timpul unei ture de bot.

> Actualizați linkurile și numele fișierelor dacă diagramele au alte denumiri sau extensii.

## Structura proiectului

```text
PokerGame/
├── PokerLogic/
├── PokerUI/
├── PokerTests/
├── Doxyfile
├── README.md
```

## Echipa

- `Preda Cristian-Andrei` — diagrame UML și prezentarea arhitecturii.
- `Lupu Mario-Daniel` — refactorizare și strategii bot (pentru nivelul mediu și greu).
- `Vișinoiu Darius-Gabriel` — documentație Doxygen.
