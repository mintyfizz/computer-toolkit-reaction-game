# Arduino Reaction Game

A five-round reaction timer for Computer Toolkit. Both players press their buttons when the buzzer sounds. The Arduino measures each reaction time and sends it to a Node-RED scoreboard over USB. A photoresistor tracks room light so the dashboard can warn the player when the room gets dark.

The sketch compiles for the Uno R3. A simulated five-round game passed through the Node-RED dashboard, including an early press and a tie. The physical board still needs a playthrough. [Setup guide and pin assignments](PLAY.md)

## How to play

1. Press and release either button to start. The LCD shows the round number and `Wait for beep...`.
2. Wait for the cue. After a random delay of 2–5 seconds, the buzzer sounds and the LCD shows `GO!`.
3. Each player has two seconds from the cue to press. The LCD shows both times, then the winning player and their time. Each screen lasts 1.2 seconds. A missing response appears as `--`. If only one player presses, that player wins.
4. An early press shows `Too early!`. Repeat that round. Equal times and rounds with no responses also replay. Only a round with a winner counts toward the five.
5. After five scored rounds, the player who won more rounds wins the game. The LCD shows the final score and fastest time. Node-RED shows both times for each round and each player’s wins, best time and average.

The Arduino times each round locally with `millis()` so USB and dashboard delays do not affect the score.

## Inputs and outputs

| Component | Role in the game |
| --- | --- |
| Pushbutton | Digital input. A press starts a game or records a reaction, depending on the current game state. |
| Microphone module | Analog input on A1. The dashboard shows the signal’s peak-to-peak amplitude in ADC counts. |
| Photoresistor | Analog input on A0. Node-RED shows the live light reading and raises a low-light warning when the sensor is covered. The game continues while the warning is active. |
| Buzzer | Audible start cue, connected to Uno pin D13. |
| Character LCD | Displays prompts, round times, and the final best time. The adjacent potentiometer adjusts the contrast. |
| USB serial | Carries light readings, scores, and false-start events from the Uno to Node-RED. |

The Uno's 5V pin feeds the red breadboard rail and GND feeds the blue rail. The final wiring diagram will include the button, photoresistor, and LCD pin assignments once they have been traced on the assembled board.

## Project files and demo materials

| File | What it contains |
| --- | --- |
| `arduino/reaction_game/reaction_game.ino` | Arduino sketch |
| `node-red/flows.json` | Exported Node-RED flow |
| `docs/wiring.svg` | Diagram of the wiring actually used |
| `docs/photos/` | Two photos of the physical setup |
| `docs/reflection.md` | What worked, a problem encountered, and one improvement |

## How to run

1. With power disconnected, match the button and LCD wires to the settings at the top of the sketch. Select your board and USB port in Arduino IDE, then upload the sketch.
2. Import `node-red/flows.json` in Node-RED. Install its listed palette dependencies if needed.
3. Set the Serial In node to the connected board's port and the same baud rate as the sketch. Close Arduino Serial Monitor before Node-RED opens the port.
4. Deploy the flow and open its scoreboard. Play a normal round, then try pressing early.

## Demo checklist

- [ ] Show the board, pushbutton, photoresistor, LCD, and buzzer.
- [ ] Play a normal round and show the result and best score live.
- [ ] Show that a false start leaves the best score unchanged.
- [ ] Cover and uncover the photoresistor during a round. Check that the warning appears and clears while the game stays playable.
- [ ] Finish five valid rounds and compare the best time on the LCD with the Node-RED scoreboard.
- [ ] Unplug and reconnect the board and confirm Node-RED reads the correct port.
- [ ] Add the final wiring diagram, two setup photos, and reflection to this repo.
- [ ] Record the 2–3 minute demo and submit it with the repository as directed in Canvas.

[Computer Toolkit assignment brief](https://thomasmore.instructure.com/courses/56865/assignments/867374)
