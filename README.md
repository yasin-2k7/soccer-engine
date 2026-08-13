# ⚽ Soccer Engine — Referee & Coach AI

A 6v6 soccer simulation built in C (C99) with SDL2, where I implemented the
rule-enforcement layer (Referee) and autonomous team AI (Coach) on top of a
provided game engine.

*Originally an assignment for FOP project — base engine and
project structure provided by [Matin B.](https://github.com/MatinB02) and
[Mani Ebrahimi](https://github.com/maniebra). Referee and Coach logic below
is my own implementation.*

## What I built

**`engine/logic/referee.c`**
- Goal detection (ball fully crossing the goal line within the goal mouth)
- Talent-limit validation (`verify_talents`) so no player exceeds the
  allowed talent sum
- Movement validation (`verify_movement`) capping speed based on a
  player's Agility talent
- Ball-possession checks before a player can enter the `SHOOTING` state
- Kickoff / set-piece rules (ball must go backward into the team's own half)

**`engine/logic/coach.c`**
- Role-based movement for Defenders, Midfielders, and Attackers
- Interception logic — players switch to `INTERCEPTING` when the ball
  enters their radius
- Basic passing logic — players look for an open, better-positioned
  teammate instead of always shooting
- Defensive positioning — defenders hold a line between the ball and
  their own goal


## Demo
![Demo](test/fop.gif)

## Tech stack

- **Language:** C (C99)
- **Graphics:** SDL2, SDL_ttf, SDL_image
- **Build system:** CMake

## Project structure

```
engine/core/        constants and vector math
engine/entities/     Ball, Player, Team definitions
engine/logic/         referee.c and coach.c — my implementation
engine/graphics/     SDL2 rendering and scene management
```

## Building & running

### Prerequisites
- GCC or Clang
- SDL2, SDL2_ttf, SDL2_image, CMake

### Build
```bash
mkdir build && cd build
cmake ..
cmake --build .
```

### Run
```bash
./soccerengine
```