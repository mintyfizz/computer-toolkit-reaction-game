# Arduino reaction game

![Arduino Uno reaction game with the LCD showing P1 Duel and P2 Clap](docs/reaction-game.jpg)

## Concept

Play five rounds on an Arduino Uno. For **Duel**, choose P1. Both players press their own button after the beep. For **Clap**, choose P2 and clap when the LCD shows **GO!**. An early reaction repeats the round.

## Tier

Tier 1 target.

## Live statistics

- **Live** shows who won each round, how close the two times were, and each player’s best and average in milliseconds.
- **History** shows the last five games and total duel wins per player.
- **Clap** shows each round’s time so you can compare it with your best and average.

## How to run

1. **Arduino:** open `arduino/reaction_game/reaction_game.ino` in Arduino IDE and install the **LiquidCrystal** library if it asks. Choose **Arduino Uno** and the board's USB port (for example `/dev/cu.usbmodem1401` on a Mac or `COM3` on Windows), then click **Upload**. Close Serial Monitor afterwards, because Node-RED needs the port.
2. **Node-RED:** install the two nodes listed in [`node-red/NODES.md`](node-red/NODES.md) from **Manage palette**, then import `node-red/flows.json`.
3. Open the **Uno USB** serial configuration node, set the Uno's port at **9600** baud, and click **Deploy**.
4. Open the dashboard at `http://127.0.0.1:1880/dashboard/reaction` (1880 is Node-RED's default port).

## Process and reflection

The first version only showed the winner. Recording both times made close rounds easier to compare. The buttons needed active-high inputs to match the wiring. Next time I’d check the button readings before writing the scoring logic.
