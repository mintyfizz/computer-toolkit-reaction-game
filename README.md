# Arduino reaction game

![Arduino Uno reaction game with the LCD showing P1 Duel and P2 Clap](docs/reaction-game.jpg)

## Concept

The game is designed for anyone who wants to test their reaction speed, alone or with another player. The collected data allows players to compare their results and track their progress over time.

## Tier

Tier 1 target.

## Light check

Duel and Clap need a light reading of **200 or higher** on A0 to start. Below 200, the LCD and the Live and Clap dashboards show **light too low**. Increase the light on the sensor, wait for the menu to return, then press P1 or P2 again. If the light drops during a game, you can finish it.

## Live statistics

- **Live:** Shows the current score, reaction times, latest winner and false starts. This helps players compare their performance and improve their timing. The light gauge shows the raw A0 reading from 0 to 1023. Red means the reading is below 200. Green means there is enough light to start.
- **History:** Shows the last five games and total duel wins per player. This helps players track their progress and see who performs more consistently.
- **Clap:** Shows reaction times for each round, along with the best and average times. This helps players identify whether they are getting faster or slower throughout the game.

## Wiring

![Tinkercad wiring for the Arduino Uno, LCD, buttons, piezo buzzer and light sensor](docs/tinkercad-wiring.jpg)

The microphone module is missing from the simulation. On the physical board, connect its analog output (AO) to A1.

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

### Plan vs. What Happened

My original plan was to build a simple reaction game with two buttons, a buzzer and an LCD screen. I also wanted to display the results on a Node-RED dashboard. During development, I added a solo clap mode, light detection and game history. These additions made the project more challenging than I originally expected, especially when making everything work together.

### Biggest Problem

The biggest problem was getting the Arduino and Node-RED to communicate correctly. Sometimes the serial connection failed, and the dashboard charts did not update as expected. I had to check the serial port, verify the data sent by the Arduino and adjust how Node-RED processed it. This taught me to test each component separately before combining everything into one working system.
