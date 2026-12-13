# Arduino reaction game

![Arduino Uno reaction game with the LCD showing P1 Duel and P2 Clap](docs/reaction-game.jpg)

## Concept

Play five rounds on an Arduino Uno. For **Duel**, choose P1. Both players press their own button after the beep. For **Clap**, choose P2 and clap when the LCD shows **GO!**. An early reaction repeats the round.

## Tier

Tier 1 target.

## Live statistics

- **Live:** Shows the current score, reaction times, latest winner and false starts. This helps players compare their performance and improve their timing.
- **History:** Shows the last five games and total duel wins per player. This helps players track their progress and see who performs more consistently.
- **Clap:** Shows reaction times for each round, along with the best and average times. This helps players identify whether they are getting faster or slower throughout the game.

## Wiring

| Component | Arduino Uno connection |
| --- | --- |
| Player 1 button | D2, with a pull-down resistor to GND |
| Player 2 button | D4, with a pull-down resistor to GND |
| Active buzzer | D13 for the signal |
| Light sensor | A0 between the photoresistor and fixed resistor |
| Sound sensor | A1 from the module’s analog output (AO) |
| LCD control | RS → D12, E → D11, R/W → GND |
| LCD data | D4 → D6, D5 → D7, D6 → D8, D7 → D9 |
| LCD power | VDD → 5V, VSS → GND |
| LCD contrast | VO → middle pin of the potentiometer, outer pins → 5V and GND |
| LCD backlight | LED+ → 5V with current limiting, LED− → GND |

Both buttons connect to 5V when pressed. All components share a common ground.

## How to run

1. **Arduino:** open `arduino/reaction_game/reaction_game.ino` in Arduino IDE and install the **LiquidCrystal** library if it asks. Choose **Arduino Uno** and the board's USB port (for example `/dev/cu.usbmodem1401` on a Mac or `COM3` on Windows), then click **Upload**. Close Serial Monitor afterwards, because Node-RED needs the port.
2. **Node-RED:** install `@flowfuse/node-red-dashboard` and `node-red-node-serialport` from **Manage palette**, then import `node-red/flows.json`.
3. Open the **Uno USB** serial configuration node, set the Uno's port at **9600** baud, and click **Deploy**.
4. Open the dashboard at `http://127.0.0.1:1880/dashboard/reaction` (1880 is Node-RED's default port).

## Process and reflection

The first version only showed the winner. Recording both times made close rounds easier to compare. The buttons needed active-high inputs to match the wiring. Next time I’d check the button readings before writing the scoring logic.
