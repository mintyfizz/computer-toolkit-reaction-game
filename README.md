# computer-toolkit-reaction-game
Arduino reaction timer and Node-RED scoreboard for Computer Toolkit.
# Arduino Reaction Game

A Computer Toolkit project: press a button as fast as you can after an LED turns on. The Arduino measures the time between the light and the press, then sends the result over USB. Node-RED will show the latest result, the best valid score, and false starts.

**Status:** Repository and project plan started. The sketch, Node-RED flow, hardware test, photos, and video are still to come.

## How a round works

1. The Arduino waits for a random delay with the LED off.
2. When the LED turns on, press the button. The Arduino records the reaction time in milliseconds.
3. Pressing before the LED comes on counts as a false start and does not change the best score.
4. Node-RED receives a result over USB serial and updates the scoreboard.

The Arduino measures reaction time locally so delays in USB or the dashboard do not affect the score.

## Planned parts and wiring

- Arduino Uno or compatible USB board with a built-in LED
- One push button, two jumper wires, and a USB data cable
- Optional breadboard for easier wiring

| Part | Connection |
| --- | --- |
| Push button | One side to digital pin D2, the other to GND |
| Status LED | Use the board's built-in LED; no external LED wiring |
| USB | Connect the Arduino to the computer for power and serial data |

The planned sketch uses `INPUT_PULLUP`: released reads HIGH, pressed reads LOW. Update this plan if the actual board or pins differ.

## Files to add

| File | What it contains |
| --- | --- |
| `arduino/reaction_game/reaction_game.ino` | Arduino sketch |
| `node-red/flows.json` | Exported Node-RED flow |
| `docs/wiring.svg` | Diagram of the wiring actually used |
| `docs/photos/` | Two photos of the physical setup |
| `docs/reflection.md` | What worked, a problem encountered, and one improvement |

## How to run once the sketch and flow are added

1. Connect the button and Arduino as shown above. Select your board and USB port in Arduino IDE, then upload the sketch.
2. Import `node-red/flows.json` in Node-RED. Install its listed palette dependencies if needed.
3. Set the Serial In node to the connected board's port and the same baud rate as the sketch. Close Arduino Serial Monitor before Node-RED opens the port.
4. Deploy the flow and open its scoreboard. Play a normal round, then try pressing early.

## Demo checklist

- [ ] Show the board, button, and LED.
- [ ] Play a normal round and show the result and best score live.
- [ ] Show that a false start leaves the best score unchanged.
- [ ] Unplug and reconnect the board and confirm Node-RED reads the correct port.
- [ ] Add the final wiring diagram, two setup photos, and reflection to this repo.
- [ ] Record the 2–3 minute demo and submit it with the repository as directed in Canvas.

[Computer Toolkit assignment brief](https://thomasmore.instructure.com/courses/56865/assignments/867374)
