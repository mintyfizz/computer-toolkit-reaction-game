# Arduino reaction game

![Arduino Uno reaction game with the LCD showing P1 Duel and P2 Clap](docs/reaction-game.jpg)

## Concept

Play five rounds on an Arduino Uno. For **Duel**, choose P1. Both players press their own button after the beep. For **Clap**, choose P2 and clap when the LCD shows **GO!**. An early reaction repeats the round.

## Tier

Tier 1 target. [20 paired light and microphone readings from the Uno, 11 December 2026](uno-sensor-sample.csv)

## Live statistics

- **Live** shows who won each round, how close the two times were, and each player’s best and average in milliseconds.
- **History** shows the last five games and total duel wins per player.
- **Clap** shows each round’s time so you can compare it with your best and average.

## How to run on Mac

Plug in the Uno, close Arduino Serial Monitor, and run one command from the project folder.

| Setup | Command |
| --- | --- |
| Game already on this Uno | `UNO_PORT=/dev/cu.usbmodem1401 /bin/bash Start.command` |
| First upload | `/bin/bash Upload-and-Play.command` |

Use your board’s USB port if it differs. The launchers install `LiquidCrystal`, `@flowfuse/node-red-dashboard` and `node-red-node-serialport`. Open the [dashboard](http://127.0.0.1:1881/dashboard/reaction).

## Process and reflection

The first version only showed the winner. Recording both times made close rounds easier to compare. The buttons needed active-high inputs to match the wiring. Next time I’d check the button readings before writing the scoring logic.
