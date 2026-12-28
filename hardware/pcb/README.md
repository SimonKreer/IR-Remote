# PCB Design

This folder contains all PCB design files and documentation.

## Files

### IR_Remote_PCB.stp
STEP 3D model of the PCB design
- Format: STEP (for CAD programs)
- Shows the 3D geometry of the board
- Useful for enclosure design

### IR_Remote_Gerber.zip
Gerber files for PCB manufacturing
- Format: Gerber RS-274X
- Copper, solder mask, paste, silkscreen, outline and drill files
- `FlyingProbeTesting.json` contains the netlist
- Board V1.0 has [known issues](../../README.md#known-issues-and-lessons-learned). The buttons need rewiring by hand. Read the issues before ordering this version

### IR_Remote_Routing.pdf
Routing diagram of the board
- Shows wiring on the board

## Assembly Notes

1. **SMD vs. THT:** Check the component list for SMD or through-hole components
2. **Heat:** The transistor converts about 19 mW while the LED is on and needs no heat sink
3. **ESD:** Discharge yourself before touching the module and the receiver

## Next Steps

- PCB Manufacturer: JLCPCB
- Assembly: Manual
