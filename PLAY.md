# Reaction game for the Uno R3

Press and release either button to start. When the buzzer sounds and the LCD shows **GO!**, press your button. Play solo or race a second player. Each round starts after a random 2–5 second wait. Each player has two seconds from the cue to press. The LCD shows both times for 1.2 seconds, then the round winner and winning time for 1.2 seconds. A missing press appears as `--`. The faster time wins. A lone responder wins by default. Early presses, equal times, and rounds with no response replay without scoring. Release both buttons between rounds. After five scored rounds, the LCD shows the overall winner by rounds won, the score, and the fastest time. Node-RED shows both players’ times, wins, bests and averages. Each player’s average includes only their recorded times in scored rounds. Press again to play a new game.

## Match the sketch to your breadboard

The pin settings are at the top of `arduino/reaction_game/reaction_game.ino`. Check the labels at both ends of each jumper with power disconnected. These are the assignments the sketch will use.

| Component | Uno pin(s) | Connection |
| --- | --- | --- |
| Light sensor | A0 | Light-dependent resistor and fixed resistor junction, or a sensor module's analog output |
| Sound sensor | A1 | Microphone module's analog output, marked AO or AOUT. Power the module according to its markings and connect its ground to Uno GND. |
| Buzzer | D13 | The default cue uses a passive piezo. For a compatible active buzzer with an active-high input, set ACTIVE_BUZZER to true. |
| Player 1 and player 2 | D2 and D4 by default | The default expects each button to connect its input to ground when pressed. If your circuit uses an external pull-down and pressing connects to 5V, set that player's ACTIVE_LOW to false. Solo play works with one button and the other default pin left free. |
| Parallel 16×2 LCD | RS → D12, E → D11, LCD D4 → D6, D5 → D7, D6 → D8, D7 → D9 by default | Match the names printed on the LCD. R/W goes to ground and VO to the contrast potentiometer's wiper. |
| USB serial | D0/RX and D1/TX | Keep both free of external jumpers for upload and the scoreboard. |

The button and LCD pins above are defaults. If your existing sketch has a working LiquidCrystal declaration, use its six pin numbers in the same order. Sensors are independent of the buttons and never score a round.

## Upload and run

1. Download and extract the repository ZIP, or clone the repository. Open `arduino/reaction_game/reaction_game.ino` in Arduino IDE and check the pin settings. If the IDE asks for the LCD library, install **LiquidCrystal** by Arduino using Library Manager.
2. Select **Arduino Uno** and the board's USB port. Close any program using the serial port, then click **Upload**. On the LCD you should see **Reaction timer / Press to start**. The potentiometer adjusts contrast.
3. For the Mac dashboard, close Arduino Serial Monitor. From the repository folder run `/bin/bash Start.command` in Terminal. First launch needs internet access to install the Node-RED dependencies. Reconnect the Uno when prompted, then wait for **Port connected** at [the local dashboard](http://127.0.0.1:1881/dashboard/reaction).
4. With the light sensor uncovered, click **Set room light**. Cover it, let the reading settle, and click **Set covered**. Covering it again should display **Low light** while play continues. Compare the sound reading in a quiet room with several claps near the microphone. The display shows peak-to-peak ADC counts. The sketch skips sound samples during the buzzer cue and for 120 ms afterward.
5. Press Control-C in Terminal before uploading another sketch. To inspect the raw lines in Arduino Serial Monitor, select **9600 baud**. Only one program can hold the serial port at once.

For an existing Node-RED installation, install `@flowfuse/node-red-dashboard` and `node-red-node-serialport`, import `node-red/flows.json`, set the serial input to your Uno's actual port at 9600 baud and deploy. Open `/dashboard/reaction` on that server.

## Check during the demo

- Press early once. The false-start counter should increase and the round number should repeat.
- Finish five valid rounds. Compare the lowest reaction time in the dashboard history with the LCD's final best.
- Start another game with either button. The new game should start at round one with a fresh scoreboard.

The sketch was compiled for the ATmega328P Uno R3. Game tests used simulated buttons and sensor readings. Confirm the wiring and scores on the physical board before your demonstration.
