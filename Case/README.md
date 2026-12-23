# Hue Pad | PLA prototype

78 x 78 x 27.5 mm before switches and caps. The rear has a 9.64 x 3.91 mm rounded USB opening with a 16 x 9 mm cable recess 1.3 mm deep. All STL files are oriented for printing.

Before installing electronics, print InsertTest.stl and try one M2.5 insert (3 mm long, 3.5 mm knurl OD). The 3.10 mm trial bore is 4 mm deep with a 0.30 mm entry chamfer and 2.90 mm screw clearance to 10 mm total depth. Check against your supplier drawing. Heat-set all four inserts flush in the bare tray and let them cool before assembly.

1. Print ClipTest135.stl (also exported as SwitchTest.stl). It copies the center opening and ribs. Insert from the bed side. Check both clips latch and test for play in both directions. The 14.00 mm opening has a 1.35 mm lip. The perimeter remains 1.50 mm. ClipTest14 and ClipTest15 are older 14.15 mm openings. Reimport the new STL into any saved slicer project.
2. Print the plate and test piece ribs up. To target the lip height, try a 0.15 mm first layer and 0.10 mm subsequent layers. Check in preview that the lip ends at 1.35 mm. Inspect for first-layer flare if the switch binds. For the upright tray start with a P1S 0.4 mm nozzle, 0.20 mm layers, 4 walls and 20% gyroid. Inspect the USB bridge. No supports intended.
3. Print BoardFitTest upright first. Leave the two floor slots free of supports and brim. Check the arms flex outward freely. Fit the headerless XIAO before installing the battery. Keep solder and leads clear of all four support pads and corner hooks. With the battery end of the board raised about 2 mm, guide the USB end under the fixed rear lips into the port opening. Spread the two free arm tips gently outward just enough to clear the board and lower it onto the pads. Release both arms and check the lips engage. Test your cable and check for play. To remove, disconnect the cable, spread the arms, lift the battery end and slide the board away from the port. Avoid forcing PLA clips. No board adhesive is needed.
4. Mount the 65 x 35 x 10 mm cell flat with removable 1 mm battery mounting tape between the guides. Route leads around the end of the divider. The CAD battery is a nominal envelope. Check actual seams, leads and connector fit.
5. Install switches on 19.05 mm centers. Hand-wire without headers. Keep pins, solder and wiring clear of the pouch. The 9 mm switch projection assumed below the plate leaves 3.6 mm above the nominal taped cell. Check the actual build before closing. Do not force the lid down.
6. Fasten the plate with four M2.5 x 6 mm pan-head machine screws. Tighten gently.

In FreeCAD show SwitchPlate and hide XIAO and BatteryEnvelope to inspect the exterior. SwitchClearances represents simplified envelopes. The STEP contains the casing only. USB cable fit and clearance with the complete wiring harness remain unconfirmed.

## Physical fit tests

Rick confirmed that the switch plate with 14.00 mm square openings and 1.35 mm clip lips passed the fit test. The XIAO ESP32-C6 retention clips also passed. Use these versions as the baseline for future changes.

