#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
if [[ "$(uname -s)" != Darwin ]]; then
    echo "This launcher is for macOS." >&2
    exit 1
fi

# Use an existing supported Node installation. Otherwise use a private copy
# of the official macOS Node 24 distribution; no system install is needed.
if ! command -v npm >/dev/null || ! node -e 'process.exit([22,24].includes(Number(process.versions.node.split(".")[0])) ? 0 : 1)' 2>/dev/null; then
    cache="$HOME/Library/Application Support/ReactionGame-NodeRED"
    mkdir -p "$cache"
    case "$(uname -m)" in
        arm64) arch=arm64 ;;
        x86_64) arch=x64 ;;
        *) echo "Unsupported Mac architecture." >&2; exit 1 ;;
    esac
    runtime="$cache/node24-$arch"
    if [[ ! -x "$runtime/bin/node" ]]; then
        echo "Downloading the official Node.js runtime for this Mac..."
        stage=$(mktemp -d "$cache/install.XXXXXX")
        trap 'rm -rf "$stage"' EXIT
        base=https://nodejs.org/dist/latest-v24.x
        curl -fsSL --retry 2 "$base/SHASUMS256.txt" -o "$stage/sums"
        archive=$(awk -v a="$arch" '$2 ~ ("^node-v[0-9.]+-darwin-" a "\\.tar\\.gz$") {print $2; exit}' "$stage/sums")
        if [[ -z "$archive" ]]; then echo "Mac runtime missing from the Node.js download list." >&2; exit 1; fi
        curl -fsSL --retry 2 "$base/$archive" -o "$stage/$archive"
        (cd "$stage" && awk -v file="$archive" '$2==file' sums | shasum -a 256 -c -)
        mkdir "$stage/node"
        tar -xzf "$stage/$archive" -C "$stage/node" --strip-components=1
        mv "$stage/node" "$runtime"
    fi
    export PATH="$runtime/bin:$PATH"
fi

fingerprint="$(shasum -a 256 node-red/package-lock.json | cut -d' ' -f1)-$(node -p 'process.versions.modules')"
if [[ ! -f node-red/node_modules/.reaction-install ]] || [[ "$(cat node-red/node_modules/.reaction-install)" != "$fingerprint" ]]; then
    echo "Installing Node-RED, FlowFuse Dashboard, and the serial input..."
    (cd node-red && npm ci --no-fund --no-audit)
    echo "$fingerprint" > node-red/node_modules/.reaction-install
fi
node launch.cjs
