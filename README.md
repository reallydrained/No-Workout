# No Workout

**A one-switch menu for GTA VI story mode on a jailbroken PS5. Turn it on and Jason and Lucia stop losing Strength and Cardio when you skip the gym.**

<img width="3840" height="2160" alt="No Workout Menu Image 1" src="https://github.com/user-attachments/assets/4204f3fe-10ec-471d-a5bc-59c37f02d585" />

## Compatibility

| | Status |
|---|---|
| Game 01.003.001 (`PPSA01547`, firmware 14.23) | Menu loads and runs |
| Game 01.002.001 | Offsets included, **untested** |
| `PPSA38500` | Supported in code, **untested** |
| [Leonida Enhanced Edition](https://github.com/lowbit/leonida-enhanced-edition) | Works alongside it |

Stat decay is still being tested over long play. Seems to work properly in testing.

## Download
### v1.0.1 can be downloaded from the Releases tab [here](https://github.com/reallydrained/No-Workout/releases/tag/1.0.1).

## Use

1. Load story mode, then send `NoWorkout-v1.0.0.elf` to your PS5 (port 9021, or Payload Manager). If the game is closed, start it within 2 minutes.
2. Press **R3 + Square** to open the menu.
3. Turn on **No Workout**.

The setting is saved, but send the payload again each time you restart the game. Settings and the log are in `/data/noworkout/`.

It only keeps the training timers topped up. It never writes your levels, and working out still counts.
```diff
- Back up your save before using (any mods) to be 100% safe.
```

## Build

On Ubuntu (or WSL on Windows), from the project folder:

```bash
sudo apt update
sudo apt install -y make git unzip wget python3 clang-18 lld-18 llvm-18 llvm-18-dev
export PATH=/usr/lib/llvm-18/bin:$PATH LLVM_CONFIG=/usr/bin/llvm-config-18

wget -P /tmp https://github.com/ps5-payload-dev/sdk/releases/download/v0.50/ps5-payload-sdk.zip
sudo unzip -o -d /opt /tmp/ps5-payload-sdk.zip

# Newer firmware needs a newer crt than the one in the v0.50 zip
git init /tmp/sdk && cd /tmp/sdk
git fetch --depth 1 https://github.com/ps5-payload-dev/sdk dfcd88c5b30c6afd60a8ee771e46fef23e6a6aa0
git checkout FETCH_HEAD
sudo env PATH="$PATH" LLVM_CONFIG="$LLVM_CONFIG" PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk make -C crt DESTDIR=/opt/ps5-payload-sdk install

cd -
make
```

The payload is written to `build/noworkout.elf`.

## Credits

A cut-down fork of [OpenLeonidaMenu](https://github.com/jamesst20/OpenLeonidaMenu) by jamesst20, under the MIT license (see `LICENSE`). Built with the [PS5 payload SDK](https://github.com/ps5-payload-dev/sdk).
