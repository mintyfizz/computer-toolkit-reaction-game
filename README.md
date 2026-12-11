# Uno reaction game

Press **P1 for Duel** or **P2 for Clap** on the LCD menu. Release the button to begin. Each game has five scored rounds. The Uno measures reaction times locally in milliseconds and sends the results to Node-RED over USB at 9600 baud.

## Play

| Mode | Cue and input | Result |
| --- | --- | --- |
| Duel | Both players wait for the beep, then press their own buttons within two seconds. | The LCD shows both times, then the round winner and the winning time. Each screen lasts 1.2 seconds. A single responder wins. A missing time is displayed as `--`. An early press, a tie or two missed presses repeats the round. The player with more round wins takes the game. |
| Clap | Watch the LCD for **GO!**, then clap once near the microphone within two seconds. The cue is silent. | The LCD shows the reaction time for each clap. An early clap or timeout repeats the round. After five valid claps, it shows the fastest time and the rounded arithmetic mean. |

## Run on a Mac

1. Extract the project and close Arduino Serial Monitor and any previous instance of this scoreboard.
2. In the packaged ZIP, open Terminal in the extracted `ReactionGame` folder and run `/bin/bash Upload-and-Play.command`. The launcher compiles and uploads the sketch, then starts Node-RED. Follow its USB reconnect prompt if shown.
3. For a manual upload, open `arduino/reaction_game/reaction_game.ino` in Arduino IDE, choose **Arduino Uno** and the board’s USB port, then click **Upload**. With the new sketch already uploaded, run `/bin/bash Start.command` to start only the dashboard. The first run downloads dependencies.
4. Open [Live](http://127.0.0.1:1881/dashboard/reaction). **Port connected** indicates that Node-RED opened the selected serial port. A changing A0 or A1 reading confirms that the sketch is sending data. Press Control-C in Terminal to stop the server before another upload.

## Dashboard

| Page | What to look for |
| --- | --- |
| [Live](http://127.0.0.1:1881/dashboard/reaction) | Current or latest duel score, side-by-side bars for both players, and each player’s best and average. A missed press has no bar and is excluded from that player’s average. The input panel shows the light on A0, sound on A1, false starts and the latest serial lines. |
| [History](http://127.0.0.1:1881/dashboard/history) | The latest five completed games across modes, newest first. The line starts at zero and plots total P1 duel wins minus total P2 duel wins after each duel. The pie shows their total duel wins. Clap games leave both duel charts unchanged. |
| [Clap](http://127.0.0.1:1881/dashboard/clap) | Reaction time by round for the current or most recent clap game, its best and average, and the five most recent completed clap games. |

The packaged launcher stores game history in the project’s Node-RED context folder between sessions.

The editor is at [Node-RED](http://127.0.0.1:1881/). The flow file is `node-red/flows.json`. To use another Node-RED installation, install `@flowfuse/node-red-dashboard` and `node-red-node-serialport`, import the flow once, select the board’s serial port in the serial configuration node and click **Deploy**. The packaged launcher supplies the port through `UNO_PORT`.

## Serial examples

Each JSON object is one line. Each game starts with a mode-tagged `game_start`. In a duel, a missed response is JSON `null`. These examples illustrate four independent messages.

```jsonl
{"event":"round","mode":"duel","round":1,"p1_ms":312,"p2_ms":398,"winner":"P1"}
{"event":"game_end","mode":"duel","winner":"P1","p1_wins":3,"p2_wins":2,"best_ms":245}
{"event":"round","mode":"clap","round":1,"ms":420}
{"event":"game_end","mode":"clap","best_ms":380,"avg_ms":455}
```

## Physical checks

Use the [setup guide](PLAY.md) and [pin diagram](docs/wiring.svg) to trace the connections. The sketch expects the light sensor on A0, the microphone’s analog output on A1 and D10 empty.

- On Live, click **Set room light**, cover the light sensor and click **Set covered**. Cover it again to see **Low light** while play continues.
- Compare A1 in a quiet room and during a clap. If ordinary background noise scores or a clear clap is missed, adjust `CLAP_THRESHOLD` at the top of the sketch and upload again. The default is 60 ADC counts of peak-to-peak change within 15 ms.
- Play one full duel and one full clap game on the board. Compare each LCD result with the matching dashboard row.

[Computer Toolkit assignment brief](https://thomasmore.instructure.com/courses/56865/assignments/867374)
