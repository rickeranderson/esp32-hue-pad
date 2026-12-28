# Hue Pad | PLA prototype

78 x 78 x 40.5 mm before switches and caps. The rear has a 9.64 x 3.91 mm rounded USB opening with a 16 x 9 mm cable recess 1.3 mm deep. All STL files are oriented for printing.

| 78 × 78 × 40.5 mm enclosure | Board and battery layout |
|:---:|:---:|
| ![Nine-key plate with four screws and a recessed USB-C port](Assembled.png) | ![Open tray with the XIAO behind the battery](Interior.png) |
| **Reinforced ESP32 supports** | **Board and retainer installed** |
| ![Gold highlights mark the two supports joining the screw posts to the battery divider](Supports.png) | ![ESP32 seated against the supports with the orange retainer between the jumper rows](BoardMount.png) |
| **Board contact faces viewed from the rear** | **Rear USB-C access** |
| ![Gold support faces brace the PCB opposite the USB-C port, with a center gap for leads](BackStops.png) | ![Rear wall with the USB-C connector centered in its recess](USB-C.png) |

The gold highlights show the **4.9 mm deep supports** printed as part of the tray. They brace the board against USB-C insertion force and leave a 6 mm gap for leads. The [board fit test](BoardFitTest.stl) includes both supports.

| Front engraving | Underside engraving |
|:---:|:---:|
| ![Fox centered on the front wall](FoxAssembly.png) | ![Fox centered on the base](FoxBottom.png) |

Both outlines are recessed 0.6 mm into the tray. The previews darken the grooves for visibility. The [front detail](FoxFront.png) is 19.35 mm wide and the underside mark is 29.03 mm wide. Keep [fox_outline.svg](fox_outline.svg) beside the FreeCAD macro when regenerating the model.

The orange [retainer](BoardRetainer.stl) fits between the GPIO headers. The blue-gray bars show the space reserved for jumper plugs. The light gray block represents the battery. Only the tray, switch plate, and retainer are printed for the finished case. The six screw heads are shown for assembly reference.

## Left-side off button

| Left wall · 6.9 mm opening | Button fit test · center hole matches the tray |
|:---:|:---:|
| ![6.9 mm mounting hole near the rear of the left wall](LeftPanel.png) | ![From the notched end, the holes are 6.8, 6.9 and 7.0 mm](ButtonFitTest.png) |

With USB-C at the back, the hole center is **20 mm from the rear edge** and **21.5 mm above the base**. The wall is 2.4 mm thick.

1. Print [ButtonFitTest.stl](ButtonFitTest.stl) upright on its flat foot using the same settings as the tray. The size labels appear only in the rendering.
2. Start with the **6.9 mm center hole**. A 6.6 mm barrel has 0.15 mm nominal clearance per side. Check that the barrel slides through without forcing it and the fastener grips the wall.
3. For a tighter fit, try **6.8 mm** under the notch. For more clearance, try **7.0 mm** at the opposite end. If another size works better, set `button_diameter` in [HuePad.FCMacro](HuePad.FCMacro) to that diameter and regenerate the tray before printing.

The model leaves a 14 mm diameter space extending 17 mm inward from the wall. Check that the actual button body, terminals and wires clear the board retainer and switches before closing the case.

## Assembly

Print [InsertTest.stl](InsertTest.stl) before the tray. All six posts use a **3.18 mm bore**, 4 mm deep, with a 0.30 mm entry chamfer. The 2.90 mm screw clearance extends to 10 mm total depth in the corner posts and 8 mm in the retainer posts.

The inserts measured 3.14 mm. The previous print needed a drill bit measuring 3.16 mm to seat them before heat pressing. Printed holes can still come out undersized. Check that the insert starts square and the knurls grip after cooling. If the full knurled body slides in freely while cold, use a smaller `insert_bore` in the macro and retest.

Heat-set all six inserts (four tall corner posts and two short board posts) flush in the bare tray and let them cool before assembly.

1. Print ClipTest135.stl (also exported as SwitchTest.stl). It copies the center opening and ribs. Insert from the bed side. Check both clips latch and test for play in both directions. The 14.00 mm opening has a 1.35 mm lip. The perimeter remains 1.50 mm. ClipTest14 and ClipTest15 are older 14.15 mm openings. Reimport the new STL into any saved slicer project.
2. Print the plate and test piece ribs up. To target the lip height, try a 0.15 mm first layer and 0.10 mm subsequent layers. Check in preview that the lip ends at 1.35 mm. Inspect for first-layer flare if the switch binds. For the upright tray start with a P1S 0.4 mm nozzle, 0.20 mm layers, 4 walls and 20% gyroid. Inspect the USB bridge. No supports intended.
3. Print **BoardFitTest.stl** and **BoardRetainer.stl** together in their supplied orientations. The test section reproduces the tray floor, both short posts, stops and USB opening. It needs two inserts. The retainer is reusable in the final tray. With the retainer removed, lift the battery end of the board about 2 mm, feed the USB end into the opening, and lower the PCB onto the four pads. Check that solder tails clear the floor (3.6 mm nominal gap) and the cable seats. Mount the retainer with its broad flat face up and its raised underside pad facing the metal shield. Use two M2.5 x 6 mm pan-head screws. The ends seat on the short posts. The pad limits lift with a nominal 0.20 mm gap above the shield. Stop if the board bends or the ends will not seat. Remove both screws before lifting the board.
4. Mount the 65 x 35 x 10 mm cell flat with removable 1 mm battery mounting tape between the guides. Route leads around the end of the divider. The CAD battery is a nominal envelope. Check actual seams, leads and connector fit.
5. Install switches on 19.05 mm centers. Use upright headers on the XIAO and route push-on jumper leads away from switch pins. Keep pins, solder and wiring clear of the pouch. The 9 mm switch projection assumed below the plate leaves 16.6 mm above the nominal taped cell. Check the actual build before closing. Do not force the lid down.
6. Fasten the plate with four M2.5 x 6 mm pan-head machine screws. Tighten gently.

In FreeCAD show SwitchPlate and hide XIAO, BoardRetainer, JumperClearances and BatteryEnvelope to inspect the exterior. SwitchClearances represents simplified envelopes. The STEP contains the casing only. USB cable fit and clearance with the complete wiring harness remain unconfirmed.

## Physical fit tests

The 14.00 mm openings and 1.35 mm lips passed the switch fit test. The screw-mounted retainer supersedes the fragile snap arms. Reprint the tray and add the separate retainer. The original switch plate still fits.

The new mount awaits a physical test. Each jumper row is modeled as a 2.60 mm wide strip reaching 16.75 mm above the PCB top. This leaves 6 mm for wires under the assumed 9 mm switch projection. Check your actual plugs, wire bend and solder joints before closing. The cut-down test piece checks the board mount only. It does not include the switch plate. For more room, increase H in the macro by the extra height needed and regenerate the tray.
