# Hue Pad V2 • Rust + ESP-IDF

This build targets the XIAO ESP32-C6 (4 MB) with the [V2 wiring](../README.md#key-layout-and-wiring). It uses the same [ZHA event blueprint](../native-v2/hue-pad-native.yaml) as the native C implementation. Keep the original ESPHome files for ESPHome devices.

The Rust application runs as a static library in the ESP-IDF main task, using stable Rust with `no_std`. It needs no Rust allocator or third-party Rust crates. ESP-IDF supplies FreeRTOS, the hardware drivers and the Zigbee stack. [bridge.c](main/bridge.c) creates SDK descriptors, handles radio callbacks and queues events. The only unsafe Rust is in [ffi.rs](src/ffi.rs). All SDK handles stay in C. Buttons, timing, ADC averaging, status reporting and network retry decisions live in [src](src/).

## Install

**Choose the correct image for the current board.** Make a backup of your current configuration and use a spare pad for the first test when possible. Nothing here automatically flashes a board. Replace COM7 with your port and run commands inside this directory in an ESP-IDF shell with esptool 5.

### Currently running the native C V2 build from this repository

The SDK, partition map, Zigbee manufacturer, model, endpoints and commands match the C build. Use only the **app image** at 0x10000 to preserve the flash areas containing pairing data. This assumes the standard unencrypted 4 MB layout in [partitions.csv](partitions.csv).

```sh
python -m esptool --chip esp32c6 --port COM7 write-flash 0x10000 build/hue_pad_rust.bin
```

Check that the device rejoins and events work before changing the existing automation. To roll back, write the original C app at the same offset using `../native-v2/build/hue_pad_native.bin`. If the pad cannot rejoin, use a fresh pairing after saving your settings. Live migration has not been tested.

### Blank board or switching from ESPHome

The ESPHome layout and automation differ. For an existing device, save the preset settings, disable the old automation and remove only the test pad from ZHA while it is online. **The following erases the selected board, including its credentials.** Only run this for a fresh installation. Use the full merged image at 0x0.

```sh
python -m esptool --chip esp32c6 --port COM7 erase-flash
python -m esptool --chip esp32c6 --port COM7 write-flash 0x0 build/merged-binary.bin
```

Open ZHA joining and reset the pad. Look for **HuePad-V2-ZB** by **Hue Pad**. Copy [the native blueprint](../native-v2/hue-pad-native.yaml) to `/config/blueprints/automation/hue_pad/`, reload automations and choose the pad and light. To return to ESPHome, remove the test pad, erase it, install [V2 ESPHome](../hue-pad-v2.yaml) over USB and pair again.

## What to check on hardware

1. Listen for `zha_event` under Home Assistant Developer Tools. Expect cluster 6, command `on` on endpoints 1–9 and `off` on endpoint 11. Endpoint 10 is unused. There are no latched key sensors. ZHA compatibility needs verification on a real coordinator.
2. Try each key after idle and in a burst. Debounce is 18 ms and the shared cooldown is 250 ms. Keys 1 and 9 fire on solo release. Hold both continuously for five seconds to request a rejoin. Release both before trying again. Rejoining can select the same parent.
3. Compare USB Serial/JTAG logs to the ZHA events. The startup line includes “V2 Rust remote”. A successful transmission status does not prove an automation ran. Offline or rejected commands are not replayed.
4. Check the battery against a meter with USB unplugged. Use the existing equal-resistor divider on GPIO0. The firmware averages up to 16 calibrated readings once per minute, reports changed attributes and refreshes every 15 minutes. The alarm sets at 3.60 V and clears at 3.75 V. Voltage-based percentage is an estimate. Charging and load affect it.
5. Measure idle current with USB unplugged and test wake from every pin. The pad uses GPIO wake, automatic light sleep, 3 s Zigbee keepalive and 5 ms scans during button activity. Recovery requests follow sustained parent failures. Radio reliability and battery life have not yet been measured.

## Build from source

Tested with ESP-IDF 6.1.1, esp-zigbee-lib 2.0.5 and stable Rust 1.100.1. In an activated ESP-IDF shell with Cargo on PATH, run:

```sh
rustup target add riscv32imac-unknown-none-elf
cargo test --locked
idf.py build merge-bin
```

CMake invokes Cargo for the ESP32-C6 and links its archive into the firmware. Both images are in the ignored `build/` directory. On the original Windows workstation, `pwsh -NoProfile -File ./build-local.ps1` uses the isolated Rust installation and local IDF tool cache, runs checks and builds both images. Its paths are machine-specific. The regular IDF build above is portable.

## Reference tests

The six standalone unit tests cover buttons, timing, recovery, battery and network scheduling. To additionally compare 100,000 simulated samples against the sibling C implementation, run these commands from this directory with a host C compiler and Rust available (PowerShell 7.4+ example):

```powershell
cargo test --locked
uv run --no-project --with ziglang python -m ziglang cc tests/reference.c -o target/reference.exe
./target/reference.exe > target/reference.txt
cargo test --locked -- --ignored
```

The trace checks key actions, charge percentage and low-battery hysteresis. It does not simulate the radio. The reference generator includes the original C header only during testing. The firmware build has no dependency on the C project's source files.
