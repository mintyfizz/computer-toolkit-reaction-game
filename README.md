# Arduino Reaction Game

A five-round reaction timer for Computer Toolkit. The player presses a button when the buzzer sounds. The Arduino measures the reaction time and sends it to a Node-RED scoreboard over USB. A photoresistor tracks room light so the dashboard can warn the player when the room gets dark.

The hardware is assembled. The Arduino sketch, Node-RED flow, and end-to-end hardware test are still pending. The sections below describe the planned behavior.

## How to play

1. Press and release the button to start. The LCD shows `Get ready...`.
2. Wait for the cue. After a random delay of 2–5 seconds, the buzzer sounds and the LCD shows `GO!`.
3. Press the button as soon as you hear the cue. The Arduino measures the time from the cue to the press in milliseconds and displays the result.
4. An early press shows `Too early!`. Repeat that round. A false start leaves the best score and the count of valid rounds unchanged.
5. After five valid rounds, the LCD shows the best time. Node-RED shows the round history, latest time, best valid time, and false starts.

The Arduino times each round locally with `millis()` so USB and dashboard delays do not affect the score.

## Inputs and outputs

| Component | Role in the game |
| --- | --- |
| Pushbutton | Digital input. A press starts a game or records a reaction, depending on the current game state. |
| Photoresistor | Analog input. Node-RED shows the live light reading and raises a low-light warning when the sensor is covered. The game continues while the warning is active. |
| Buzzer | Audible start cue, connected to Uno pin D13. |
| Character LCD | Displays prompts, round times, and the final best time. The adjacent potentiometer adjusts the contrast. |
| USB serial | Carries light readings, scores, and false-start events from the Uno to Node-RED. |

The Uno's 5V pin feeds the red breadboard rail and GND feeds the blue rail. The final wiring diagram will include the button, photoresistor, and LCD pin assignments once they have been traced on the assembled board.

## Files to add

| File | What it contains |
| --- | --- |
| `arduino/reaction_game/reaction_game.ino` | Arduino sketch |
| `node-red/flows.json` | Exported Node-RED flow |
| `docs/wiring.svg` | Diagram of the wiring actually used |
| `docs/photos/` | Two photos of the physical setup |
| `docs/reflection.md` | What worked, a problem encountered, and one improvement |

## How to run once the sketch and flow are added

1. Connect the hardware according to the final wiring diagram. Select your board and USB port in Arduino IDE, then upload the sketch.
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
