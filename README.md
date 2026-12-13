# Arduino reaction game

![Arduino Uno reaction game with the LCD showing P1 Duel and P2 Clap](docs/reaction-game.jpg)

## Concept

The game is designed for anyone who wants to test their reaction speed, alone or with another player. The collected data allows players to compare their results and track their progress over time.

## Tier

### Tier 1 project checklist

- [x] Explain who the game is for and how it measures reaction speed.
- [x] Read two sensors using the Arduino Uno. A0 measures light and A1 detects claps.
- [x] Use two buttons for Duel mode, a buzzer for the start signal and a 16×2 LCD for instructions and results.
- [x] Send sensor readings and game results to Node-RED over USB at 9600 baud.
- [x] Check incoming readings and ignore duplicate rounds before updating the score.
- [x] Show the live sound level and a light gauge with a range of 0–1023.
- [x] Convert the light reading to volts using `raw × 5 / 1023`.
- [x] Show recent light readings and reaction times on charts.
- [x] Display the best and average clap times, duel wins and the last five games.
- [x] Show a low-light warning and block new games below a fixed reading of 200.
- [x] Include a wiring diagram, setup instructions and comments in the [Arduino sketch](arduino/reaction_game/reaction_game.ino) and [Node-RED flow](node-red/flows.json).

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

### AI Reflection

I used Codex to help me understand the wiring of certain components and how to structure my project. It also helped me improve the dashboard and identify some edge cases that needed extra attention, such as false starts, which I struggled with a lot.

Throughout the process, I learned the importance of testing the suggested solutions on the actual hardware and adapting them to my project.

## Sources

### Arduino and electronics

- [Arduino – Read Analog Voltage](https://docs.arduino.cc/built-in-examples/basics/ReadAnalogVoltage/) explains how to convert a reading from 0–1023 into volts using a 5 V reference.
- [Arduino – Debounce](https://docs.arduino.cc/built-in-examples/digital/Debounce/) explains how to stop a single button press from registering several times.
- [Arduino – LCD Displays](https://docs.arduino.cc/learn/electronics/lcd-displays/) covers wiring the LCD and displaying text with LiquidCrystal.
- [Adafruit – Measuring Sound Levels](https://learn.adafruit.com/adafruit-microphone-amplifier-breakout/measuring-sound-levels) explains how to measure the difference between the highest and lowest microphone readings over a short period. The game uses this difference to detect a clap.

### Node-RED and dashboard

- [Node-RED – Serial Port](https://flows.nodered.org/node/node-red-node-serialport) covers receiving the Arduino’s messages over USB.
- [Node-RED – Writing Functions](https://nodered.org/docs/user-guide/writing-functions) explains how to process messages, remember scores and send results to different dashboard widgets.
- [FlowFuse – Dashboard Gauge](https://dashboard.flowfuse.com/nodes/widgets/ui-gauge.html) explains how to set the light gauge’s range and colour the sections below and above the starting threshold.
