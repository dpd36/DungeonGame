# Debug Console

## Purpose
The debug console is an in-game developer UI overlay. It appears as a single-line input bar at the bottom of the game window.

The console is for debug commands only. It must stay separate from gameplay logic and ECS systems.

## Toggle Keys
Open / close the console with:

- Backquote: `~`
- F1

When the console is open:

- Gameplay input is blocked.
- Text input goes only to the console.
- Player movement, attack, jump, and other gameplay actions should not run.

When the console is closed:

- Console input is ignored.
- Gameplay input resumes normally.

## Current Commands

### `help`
Shows the available commands.

### `echo <text>`
Prints the text back into the console log.

Example:

```txt
echo hello world