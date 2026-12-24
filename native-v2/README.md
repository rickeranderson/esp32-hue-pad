# Hue Pad V2 · Native Zigbee prototype

Standalone ESP-IDF C firmware for the 4 MB XIAO ESP32-C6 with [V2 wiring](../README.md#key-layout-and-wiring). No ESPHome or Arduino runtime. Built with ESP-IDF 6.1.1 and Espressif esp-zigbee-lib 2.0.5. The build and local logic tests passed. Joining, ZHA event delivery, wake behavior and battery life still need hardware validation.

## Before switching

Use a spare board if available. A native install replaces the firmware on that board. The native partition layout and Zigbee descriptors differ from ESPHome. Save the current automation settings and disable the previous automation for the pad under test. Leave any other pads alone.

For a previously paired board, remove only that pad from ZHA while it is online before switching firmware. The same radio has the same IEEE address, so cached descriptors may otherwise hide the new endpoints. Removal can change Home Assistant device references. Plan to pair again when switching back.

## Install over USB

Use a USB data cable. Replace COM7 with the actual XIAO port. Run commands from this directory in an ESP-IDF 6.1.1 shell. Build from source with:

```sh
idf.py build
idf.py merge-bin
```

The merged image is `build/merged-binary.bin`. It contains the bootloader, partition table and app. **First installation or migration only:** after confirming the target port, erase the board and write the merged image at offset 0. This clears stored credentials and all other flash data. Skip the build step if using the supplied merged image.

```sh
python -m esptool --chip esp32c6 --port COM7 erase-flash
python -m esptool --chip esp32c6 --port COM7 write-flash 0x0 build/merged-binary.bin
```

For later native updates with the same partition layout, use `idf.py -p COM7 flash monitor` from the built project. Avoid writing the merged image again because it also covers the NVS region. The app-only image is not a full USB install. USB Serial/JTAG carries logs so D6 and D7 remain available for switches. The USB connection may drop during sleep. Use BOOT held while tapping RESET if download mode is needed.

## Pair and test

1. Open ZHA for joining near a powered router. Reset the pad. A new board retries joining, backing off to once a minute. Look for **HuePad-V2-ZB** by **Hue Pad**.
2. In Home Assistant Developer Tools → Events, listen for `zha_event`. Tap a key. Check the event before installing the automation. A normal color press should report the remote’s device ID, cluster 6, source endpoint 1–9 and command `on`. Key 10 should report endpoint 11 and command `off`. There are no key binary sensors.
3. Copy [hue-pad-native.yaml](hue-pad-native.yaml) into `/config/blueprints/automation/hue_pad/` and reload automations. Create **Hue Pad V2 • Native Zigbee remote**. Pick this ZHA device and a light or group. Each preset can use RGB or white temperature. The blueprint leaves brightness unspecified. The original ESPHome blueprint remains separate.
4. Test single presses, rapid alternation, a press after idle, and the recovery shortcut. Compare USB logs with ZHA events and automation traces. A transmission status of 0 indicates stack success, not proof the automation ran. If events are missing, collect a log and ZHA diagnostics before changing the blueprint. ZHA may need a device-specific quirk if it does not relay these client commands.
5. To return to ESPHome, remove the test device in ZHA, erase the board, install [the original V2 configuration](../hue-pad-v2.yaml) over USB and pair again. Reassign any changed entities in the previous automation.

## Hardware and behavior

| Input | XIAO | GPIO | Native action |
|---|---|---|---|
| Keys 1–3 | D7, D1, D2 | 17, 1, 2 | On from endpoints 1–3 |
| Keys 4–6 | D3, D4, D5 | 21, 22, 23 | On from endpoints 4–6 |
| Keys 7–9 | D8, D9, D10 | 19, 20, 18 | On from endpoints 7–9 |
| Key 10 | D6 | 16 | Off from endpoint 11 |
| Battery divider | D0 | 0 | Power Configuration on endpoint 1 |

- Active-low switches share ground. Keep the existing off-button series resistor. The device sends one On/Off client command to coordinator 0x0000, endpoint 1 per accepted action. No release report is needed. Offline or rejected presses are discarded to avoid replaying a stale color.
- The input task waits for a low-level interrupt when idle. It scans every 5 ms during activity, debounces for 18 ms, and limits ordinary actions to one per 250 ms. Keys 1 and 9 act on solo release. Hold both for five seconds to request a credential-preserving rejoin. Releasing early cancels it. The network may pick the same parent.
- Sleepy end device with 3 s keepalive and automatic light sleep. Repeated parent failures can request a rejoin. Compare battery current with USB unplugged. See [Espressif’s sleep notes](https://docs.espressif.com/projects/esp-zigbee-sdk/en/latest/esp32c6/faq.html).
- Use the V2 equal-resistor divider at D0. Only its midpoint connects to the ADC. Sixteen calibrated samples every minute feed an approximate single-cell voltage curve. The device reports changes and refreshes every 15 minutes. Low battery sets at 3.60 V and clears at 3.75 V. The standard battery alarm attribute replaces the old endpoint 10 warning. ZHA may not expose it separately. The previous binary-sensor status helper does not apply. Ignore voltage readings on USB without a cell.

## Local tests

Run with a host C compiler and Python with PyYAML and Jinja2, or use the following commands on Windows with uv. These simulate input edges and expected event payloads without a radio.

```powershell
uv run --no-project --with ziglang python -m ziglang cc tests/test_pad.c -o build/test_pad.exe
./build/test_pad.exe
uv run --no-project --with pyyaml --with jinja2 python tests/test_blueprint.py
```
