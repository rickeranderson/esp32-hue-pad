# Hue Pad

A battery-powered Philips Hue remote with nine color keys and an optional tenth button to turn the lights off. Press a colored key to turn on a light or group in Home Assistant and set its RGB color or white light temperature. Change any of the nine presets in Home Assistant without reflashing the pad.

The design uses a Seeed Studio XIAO ESP32-C6, hand-wired mechanical switches, and a 3D-printed case with a rear USB-C charging port. ESPHome reports key presses over Zigbee to ZHA. Home Assistant runs the color automation, so the lights can stay on their existing Hue integration.

| 78 × 78 × 40.5 mm enclosure | Board and battery layout |
|:---:|:---:|
| ![Nine-key plate with four screws and a recessed USB-C port](Case/Assembled.png) | ![Open tray with the XIAO behind the battery](Case/Interior.png) |
| **Reinforced ESP32 supports** | **Board and retainer installed** |
| ![Gold highlights mark the two supports joining the screw posts to the battery divider](Case/Supports.png) | ![ESP32 seated against the supports with the orange retainer between the jumper rows](Case/BoardMount.png) |
| **Board contact faces viewed from the rear** | **Rear USB-C access** |
| ![Gold support faces brace the PCB opposite the USB-C port, with a center gap for leads](Case/BackStops.png) | ![Rear wall with the USB-C connector centered in its recess](Case/USB-C.png) |

The gold highlights show the **4.9 mm deep supports** printed as part of the tray. They brace the board against USB-C insertion force and leave a 6 mm gap for leads. The [board fit test](Case/BoardFitTest.stl) includes both supports.

| Front engraving | Underside engraving |
|:---:|:---:|
| ![Fox centered on the front wall](Case/FoxAssembly.png) | ![Fox centered on the base](Case/FoxBottom.png) |

Both outlines are recessed 0.6 mm into the tray. The previews darken the grooves for visibility. The [front detail](Case/FoxFront.png) is 19.35 mm wide and the underside mark is 29.03 mm wide. Keep [fox_outline.svg](Case/fox_outline.svg) beside the FreeCAD macro when regenerating the model.

The orange [retainer](Case/BoardRetainer.stl) fits between the GPIO headers. The blue-gray bars show the space reserved for jumper plugs. The light gray block represents the battery. Only the tray, switch plate, and retainer are printed for the finished case. The six screw heads are shown for assembly reference.

**Prototype status** — The switches passed a physical fit test. The new supports await a physical test.

**Upgrading an existing case** — Reuse the plate and retainer. Try the updated [board test section](Case/BoardFitTest.stl) first. With the retainer screwed down and the battery disconnected, insert and remove your usual USB-C cable several times. Check that the plug seats fully, both supports stay intact, and the board stays seated. Then print the [replacement tray](Case/Tray.stl).

## Which YAML goes where?

| File | Destination | Purpose |
|---|---|---|
| [hue-pad-v1.yaml](hue-pad-v1.yaml) | ESPHome Device Builder | Original nine-key pad. Key 1 uses D0. No voltage divider or off button. |
| [hue-pad-v2.yaml](hue-pad-v2.yaml) | ESPHome Device Builder | Key 1 uses D7. D0 reads battery voltage and D6 accepts the optional off button. |
| [hue-pad-colors.yaml](hue-pad-colors.yaml) | Home Assistant | Create an automation that maps nine keys to colors and the tenth to lights off. |

The firmware declares **ESPHome 2026.12.0 or later**. Check your installed version before building. You also need a Zigbee coordinator configured with [ZHA](https://www.home-assistant.io/integrations/zha/) and a color-capable light or light group in Home Assistant.

## Parts

| Quantity | Part |
|---:|---|
| 1 | Seeed Studio XIAO ESP32-C6 with upright headers and push-on female jumper leads |
| 1 each | Normally open momentary push button and 1 kΩ series resistor for the optional off button |
| 9 | Akko Creamy Cyan clicky switches |
| 9 | Blank 1u MX-compatible keycaps in your preset colors |
| 1 | MakerFocus 3.7 V, 3000 mAh rechargeable LiPo, nominally 65 × 35 × 10 mm |
| 1 pair | 1.25 mm two-pin battery connector and matching lead |
| 1 each | PLA [tray](Case/Tray.stl), [board retainer](Case/BoardRetainer.stl) and [switch plate](Case/SwitchPlate.stl) |
| 6 each | M2.5 brass heat-set inserts, 3 mm long (3.14 mm measured diameter, 3.18 mm CAD bore), and M2.5 × 6 mm pan-head machine screws |
| 2 or 4 | Two 200 kΩ resistors or four 100 kΩ resistors (1% recommended) for the V2 battery divider |
| As needed | Insulated hookup wire, solder, and 1 mm removable battery mounting tape |

See [parts.csv](parts.csv) for product links, [board documentation](ESP32C6_Docs/) for the pinout and schematic, and [battery references](Battery_Docs/) for the pack dimensions.

## Print and assemble

The case measures **78 × 78 × 40.5 mm** before switches and keycaps. The [case guide](Case/README.md) covers Bambu P1S settings, board installation, and assembly clearances.

1. Print the [switch sample](Case/ClipTest135.stl), [board test section](Case/BoardFitTest.stl) with its [retainer](Case/BoardRetainer.stl), and [insert post](Case/InsertTest.stl) in the same PLA as the case. The current plate uses 14.00 mm square openings, 1.35 mm clip lips, and 19.05 mm key spacing.
2. Print the tray upright and the plate face down with the ribs up. Check that the slicer preview preserves the 1.35 mm lips. Heat-set all six inserts flush in the empty tray and let them cool.
3. Seat the switches from the smooth side of the plate. Wire them using the table below with USB and battery power disconnected. Leave enough slack to lift the plate for servicing.
4. Guide the USB end into the opening and lower the board onto its supports. Secure the retainer to the two short posts with two M2.5 × 6 mm screws. Its tongue fits between the header rows. Connect the jumper leads. Check the USB cable fits. Test all installed buttons on USB power before fitting the battery.
5. Disconnect USB. Verify connector polarity against [Seeed’s battery wiring guide](https://wiki.seeedstudio.com/xiao_esp32c6_getting_started/#battery-usage) before connecting the cell to the battery pads. Secure the pack flat between the guides with removable tape.
6. Check that switch pins, solder joints, and wires clear the battery pouch. The plate should rest on the posts without pressure. Fit the four machine screws and tighten gently.

## Key layout and wiring

View the pad from above with USB-C at the back. Number the keys left to right, starting at the top. Each switch connects its own GPIO to a shared GND wire. The firmware enables internal pull-ups and treats a closed switch as a press.

| Left | Center | Right |
|---|---|---|
| 🔴 **1 · Red**<br>V1 D0 / GPIO0<br>V2 D7 / GPIO17 | 🟠 **2 · Orange**<br>D1 / GPIO1 | 🟡 **3 · Yellow**<br>D2 / GPIO2 |
| 🟢 **4 · Green**<br>D3 / GPIO21 | 🩵 **5 · Cyan**<br>D4 / GPIO22 | 🔵 **6 · Blue**<br>D5 / GPIO23 |
| 🟣 **7 · Purple**<br>D8 / GPIO19 | 🩷 **8 · Pink**<br>D9 / GPIO20 | ⚪ **9 · Warm white**<br>D10 / GPIO18 |

The bottom row starts at **D8**. V1 leaves D6 and D7 unused. The nine color keys use Zigbee endpoints 1–9.

### Wiring schematics

Choose the diagram for your hardware. **D0 connects to Key 1 on V1 and to the battery divider on V2.** The diagrams group pins by function. Follow the pin labels on the board for physical placement.

[Open V2 at full size](wiring-v2.svg) · [Open V1 at full size](wiring-v1.svg)

![V2 wiring with nine color keys, a side button through 1 kΩ on D6, and a four-resistor divider feeding D0](wiring-v2.svg)

For V2, connect D0 to the junction between R2 and R3. If using two 200 kΩ resistors, replace R1 and R2 with one and R3 and R4 with the other.

<details>
<summary>V1 wiring diagram · nine keys without battery monitoring</summary>

![V1 wiring with Key 1 on D0, nine switches sharing ground, and a LiPo connected to the battery pads](wiring-v1.svg)

</details>

### Key 10 · Lights off (V2 only)

Connect a normally open momentary button to **D6 (GPIO16)** and the shared ground with power disconnected. D6 doubles as UART TX, so the series resistor limits current if the switch is held during startup. Keep UART logging off this pin.

```text
D6 (GPIO16) ----[ 1 kΩ ]---- push button ---- GND
```

The off button uses **endpoint 11**. Endpoint 10 remains the battery warning. Leave D6 unconnected and the blueprint input empty if you skip the button.

| Left wall · 6.9 mm opening | Button fit test · center hole matches the tray |
|:---:|:---:|
| ![6.9 mm mounting hole near the rear of the left wall](Case/LeftPanel.png) | ![From the notched end, the holes are 6.8, 6.9 and 7.0 mm](Case/ButtonFitTest.png) |

The **6.9 mm** opening allows 0.15 mm of nominal clearance per side for a 6.6 mm barrel. Print the [button fit test](Case/ButtonFitTest.stl) upright with your tray settings. Try the center hole first. See the [case guide](Case/README.md#left-side-off-button) for mounting dimensions and fit adjustments.

### Rapid presses (diagnostic firmware)

All buttons on either version share a 250 ms cooldown. After a key action is accepted, the pad ignores any additional key actions during that interval, including Lights off. Ignored actions are discarded and do not restart the timer. Keys 1 and 9 are evaluated on solo release. Other keys are evaluated on press. Releases always pass through the cooldown, with a 150 ms delay before the reported state returns to Off. The recovery shortcut bypasses this limit.

To test, alternate two keys about half a second apart, then try a rapid burst. Wait one second and press a different key. Skipped taps during the burst are expected. A continuing loss of response after the pause is the fault being investigated.

### Recover a weak Zigbee connection

The firmware compiled with ESPHome 2026.12.2. The rejoin shortcut still needs a live ZHA test.

Move the pad close to a powered router on the same ZHA network. Hold **Key 1 (top left) and Key 9 (bottom right) together for five seconds**, then release both. The pad requests a rejoin locally using its existing network credentials. It can do this even when button events are failing to reach Home Assistant. No pairing mode or factory reset is needed. A rejoin can select the same parent again.

- Hold both continuously. Releasing either early cancels the timer. Both color actions are suppressed for overlapping presses.
- Pressing either corner key alone sends its preset on release. Other keys still act on press.
- Allow time to reconnect, then test a normal key. If recovery is already underway, the shortcut skips the extra request. Release both keys before retrying.
- To add this shortcut to an existing pad, flash the firmware for your wiring over USB. The Home Assistant blueprint and wiring stay the same.

## Battery monitoring (V2 only)

**Converting V1 wiring to V2? Move the signal wire for Key 1 from D0 to D7 (GPIO17).** Leave the shared ground in place. Disconnect USB and the battery before soldering. Wire two equal resistors as shown in [Seeed’s battery measurement guide](https://wiki.seeedstudio.com/xiao_esp32c6_getting_started/#reading-battery-voltage).

```text
BAT+ ----[ 200 kΩ ]----+----[ 200 kΩ ]---- GND
                       |
                    A0 / D0 (GPIO0)
```

Only the midpoint connects to A0. Never connect BAT+ directly to a GPIO. The two 200 kΩ resistors draw about 10 µA at 4 V, including during sleep. With a 4.0 V cell, expect about 2.0 V at A0. Verify the wiring with a meter before relying on the readings.

Every minute the XIAO averages 16 ADC samples. The [Zigbee Power Configuration cluster](https://esphome.io/components/zigbee/) reports an estimated percentage and voltage. In ZHA, look for voltage in the battery entity’s attributes. The percentage uses an approximate LiPo curve. Charging and load affect it. Ignore readings without a connected cell.

**Needs charging** is a separate binary sensor on endpoint 10. It turns on at or below 3.60 V and clears at or above 3.75 V. Between those limits it keeps its last state, starting at Normal after a reboot in that band. These are reminder thresholds, not cell protection. The charging LED is wired to the charger chip, so voltage alone cannot identify active charging.

### Optional Home Assistant power status

For a readable label, create a [Template sensor helper](https://www.home-assistant.io/integrations/template/) named **Hue Pad Power Status**. Paste this into the state field, replacing the example entity ID with the endpoint 10 binary sensor from ZHA.

```jinja
{% set low = states('binary_sensor.hue_pad_needs_charging') %}
{{ {'on': 'Needs charging', 'off': 'Normal'}.get(low, 'Unknown') }}
```

## Flash, pair, and assign colors

1. Load the V1 or V2 YAML matching your wiring into ESPHome Device Builder, validate it, and install over a USB data cable. If using the ESPHome CLI from the repository root, use the commands below for V1. Substitute `hue-pad-v2.yaml` in both commands for V2.

   ```sh
   esphome config hue-pad-v1.yaml
   esphome run hue-pad-v1.yaml
   ```

2. In Home Assistant, start adding a device through ZHA. Power up the pad and check that the device exposes the nine color keys. V2 also exposes the endpoint 11 off button, the Needs charging binary sensor, and the battery entity. Press and release each key to identify its sensor before creating the automation.
3. Copy [hue-pad-colors.yaml](hue-pad-colors.yaml) to `/config/blueprints/automation/hue_pad/hue-pad-colors.yaml`, creating the folder if necessary. Reload automations if the blueprint does not appear.
4. Open **Settings → Automations & scenes → Blueprints** and create an automation from **Hue Pad • Nine colors and off**. Select the target light or group and assign the nine color sensors in reading order. Leave Key 10 blank for V1. For V2 with the off button installed, select endpoint 11. Save the automation.
5. Check each color key. If fitted, press Key 10 twice. The target should stay off after both presses. Press another color key to turn it back on. Edit the automation to customize each preset.

### RGB colors and white light

To add temperature controls to an existing nine-color automation, replace the blueprint at the same path and reload automations. No firmware change is needed. Existing RGB presets stay active by default.

For any key from 1 to 9, enable **Use white light instead of RGB** and choose a temperature supported by the light or group. Try 2700 K for warm white, 4000 K for neutral white, or 6500 K for cool daylight. For example, enable this on Key 9 to use the bulb’s white mode. Turn the option off to return to the saved RGB color.

Each button triggers on an `off` to `on` transition. Key 10 calls `light.turn_off`. Keys 1–9 call `light.turn_on` with either `rgb_color` or `color_temp_kelvin` and leave brightness unspecified. If the sensor changes state but the light does not respond, check the automation trace and the target light’s color support.

## Design files

Open [HuePad.FCStd](Case/HuePad.FCStd) in FreeCAD to inspect the assembly, or use the [STEP export](Case/HuePad.step) for the enclosure geometry. The [FreeCAD macro](Case/HuePad.FCMacro) regenerates the model. Set its `root` variable to your local checkout with a trailing slash before running it. It overwrites generated files in `Case/`.
