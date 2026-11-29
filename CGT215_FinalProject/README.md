# CGT 215 Final Project Beta - Pac-Man

Mahina Yasutake

This project recreates one complete Pac-Man-style maze in C++ with SFML 2.6.1. The goal is to eat every pellet while avoiding the four ghosts.

## Implemented features

- Grid-based maze movement with queued turns
- Side tunnel wrapping
- Regular pellets and four power pellets
- Four ghosts with distinct targeting behavior
- Frightened ghosts that can be eaten during power mode
- Score, three lives, game-over state, and level-complete state
- Bonus fruit worth 500 points
- Procedurally generated gameplay sound effects
- Additional feature: a cyan Ghost Freeze Bonus appears after part of the maze is cleared; collecting it freezes all ghosts for five seconds and displays a countdown

## Controls

- Arrow keys or WASD: move
- P: pause or resume
- R: restart the game
- Enter or Space: restart after winning or losing
- Escape: quit

## Build and run

1. Open `CGT215_FinalProject.sln` in Visual Studio 2022.
2. Select `Release` and `x64`.
3. Build and run the project.

The project uses the local SFML 2.6.1 installation from the CGT 215 labs. If SFML is installed elsewhere, set the `SFML_ROOT` environment variable to the folder containing `include`, `lib`, and `bin`, or update the `SFMLRoot` fallback in the project file.

The Release post-build step copies the required SFML DLLs and `arial.ttf` beside the executable.

The submitted ZIP also contains a ready-to-run `Release` folder. Double-click `RUN_GAME.bat` from the extracted project folder to launch that build without compiling it first.

## Beta status

The required gameplay loop and Ghost Freeze Bonus are implemented and compile successfully. This is a beta release, so movement timing, ghost balancing, maze appearance, and sound design can be refined for the final submission.
