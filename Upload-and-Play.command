#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"

fail() { echo "$*" >&2; exit 1; }
[[ "$(uname -s)" == Darwin ]] || fail "Open this launcher on the Mac connected to your Uno."

echo "Reaction game for the classic Arduino / ELEGOO Uno R3"
echo "The game uses D13 for the buzzer, A0 for light and A1 for sound."
echo "Before plugging in, check buttons D2/D4 and LCD RS,E,D4,D5,D6,D7 on D12,D11,D6,D7,D8,D9."
echo "Close Arduino Serial Monitor and any previous scoreboard window."

cli=$(command -v arduino-cli || true)
if [[ -z "$cli" ]]; then
    for app in "/Applications/Arduino IDE.app" "$HOME/Applications/Arduino IDE.app"; do
        candidate="$app/Contents/Resources/app/lib/backend/resources/arduino-cli"
        if [[ -x "$candidate" ]]; then cli="$candidate"; break; fi
    done
fi
if [[ -z "$cli" ]]; then
    case "$(uname -m)" in
        arm64) arch=ARM64; digest=723f8ddaf4875e87a20380c88c15ff9d55916c3c80cb432f1f980ea32cec2341 ;;
        x86_64) arch=64bit; digest=a0ca73f7e599d33a532fb2b1f8af9260541d990a684988bf8208abb42be83ced ;;
        *) fail "This launcher supports Intel and Apple silicon Macs." ;;
    esac
    cache="$HOME/Library/Application Support/ReactionGame-NodeRED/cli-1.3.1-$arch"
    mkdir -p "$cache"
    cli="$cache/arduino-cli"
    if [[ ! -x "$cli" ]]; then
        echo "Downloading Arduino CLI from Arduino's official release..."
        stage=$(mktemp -d "$cache/download.XXXXXX")
        trap 'rm -rf "$stage"' EXIT
        url="https://github.com/arduino/arduino-cli/releases/download/v1.3.1/arduino-cli_1.3.1_macOS_$arch.tar.gz"
        curl -fLSs --retry 2 "$url" -o "$stage/cli.tgz"
        (cd "$stage" && echo "$digest  cli.tgz" | shasum -a 256 -c -)
        tar -xzf "$stage/cli.tgz" -C "$stage" arduino-cli
        mv "$stage/arduino-cli" "$cli"
        rm -rf "$stage"
        trap - EXIT
    fi
fi

if ! "$cli" core list | awk '$1=="arduino:avr"{found=1} END{exit !found}'; then
    echo "Installing Arduino's Uno board support..."
    "$cli" core update-index
    "$cli" core install arduino:avr
fi
if ! "$cli" lib list | awk '$1=="LiquidCrystal"{found=1} END{exit !found}'; then
    echo "Installing the LCD library..."
    "$cli" lib update-index
    "$cli" lib install "LiquidCrystal@1.0.7"
fi

echo "Compiling the game..."
build=$(mktemp -d "${TMPDIR:-/tmp}/reaction-uno.XXXXXX")
trap 'rm -rf "$build"' EXIT
sketch="$PWD/arduino/reaction_game"
"$cli" compile --fqbn arduino:avr:uno --output-dir "$build" "$sketch"

echo "Connect the Uno with a USB data cable. Waiting for USB..."
while true; do
    listing=$("$cli" board list)
    port_rows=()
    count=0
    while IFS= read -r row; do
        if [[ -n "$row" ]]; then
            port_rows[count]="$row"
            count=$((count+1))
        fi
    done < <(awk '$1 ~ /^\/dev\/cu\.(usbmodem|usbserial|wchusbserial|SLAB_USBtoUART)/ {print}' <<<"$listing")
    if ((count>0)); then break; fi
    sleep 2
done

if ((count==1)) && [[ " ${port_rows[0]} " =~ [[:space:]]arduino:avr:uno[[:space:]] ]]; then
    port=${port_rows[0]%%[[:space:]]*}
else
    echo "Which USB port belongs to your Uno R3? Uploading replaces the sketch on that board."
    for ((i=0;i<count;i++)); do echo "  $((i+1))) ${port_rows[i]}"; done
    while true; do
        read -r -p "Type the Uno's number, or q to exit: " choice || exit 1
        [[ "$choice" != q ]] || exit 0
        if [[ "$choice" =~ ^[1-9][0-9]{0,2}$ ]] && ((choice<=count)); then
            row=${port_rows[choice-1]}
            if [[ "$row" =~ [[:space:]][a-zA-Z0-9_-]+:[a-zA-Z0-9_-]+:[a-zA-Z0-9_-]+ ]] && [[ ! " $row " =~ [[:space:]]arduino:avr:uno[[:space:]] ]]; then
                echo "Arduino identified this as a different board. Connect the Uno R3 and relaunch."
                exit 1
            fi
            port=${row%%[[:space:]]*}
            break
        fi
    done
fi

echo "Uploading to $port and verifying the board's flash..."
"$cli" upload --fqbn arduino:avr:uno --port "$port" --verify --input-dir "$build" "$sketch"
echo "Upload verified. Starting the scoreboard..."
rm -rf "$build"
trap - EXIT
export UNO_PORT="$port"
exec /bin/bash "$PWD/Start.command"
