# Calculations for Schematic Design

This document contains the technical calculations and design decisions for the IR Remote schematic.

## LED Current (TSAL6200)

Values from the schematic: R2 = 37 Ω in series with the LED, R1 = 470 Ω at the transistor base, R4 = 10 kΩ from base to ground.

Assumptions: supply 5 V, LED forward voltage about 1.5 V, V_CE(sat) about 0.2 V, V_BE about 0.7 V, GPIO high level 3.3 V.

```
I_LED = (5 - 1.5 - 0.2) / 37 = about 89 mA
```

This is the current while the LED is on. The signal is pulsed with the carrier, so the average is lower.

## Transistor Saturation (2N2222A)

```
I_R1 = (3.3 - 0.7) / 470   = about 5.5 mA   (load on the GPIO)
I_R4 = 0.7 / 10000         = about 0.07 mA
I_B  = I_R1 - I_R4         = about 5.5 mA
I_C / I_B = 89 / 5.5       = about 16
```

The transistor only has to amplify by about 16, so it is driven well into saturation. R4 keeps it switched off while the GPIO is not yet configured.

```
P_transistor = 0.2 V × 89 mA = about 18 mW
P_LED        = 1.5 V × 89 mA = about 134 mW (while on)
P_R2         = 37 Ω × (89 mA)² = about 293 mW (while on)
```

---

## Filtering for IR Receiver (TSOP38238)

### Problem Statement

The IR receiver output can be affected by:
- Power supply noise from rapid LED switching
- Electromagnetic interference from logic circuits
- Thermal drift in the receiver

### Solution: RC Low-Pass Filter

**Component Selection:**
- **R6** = 100 Ω (current-limiting resistor)
- **C2** = 100 nF (decoupling capacitor)

**Cutoff Frequency:**
```
fc = 1 / (2π × 100 × 100×10⁻⁹) = about 15.9 kHz
```

The filter sits in the supply line of the receiver, not in the signal line, so it does not weaken the IR signal. Noise on the supply above about 16 kHz is reduced. C3 (10 µF) in parallel lowers the cutoff frequency further.

---

## Power Supply Decoupling

| Capacitor | Value | Rail | Purpose |
|---|---|---|---|
| C1 | 100 nF | 5 V | Fast switching noise of the LED stage |
| C4 | 10 µF | 5 V | Energy buffer for the LED pulses |
| C2 | 100 nF | 3.3 V, receiver | Noise filter together with R6 |
| C3 | 10 µF | 3.3 V, receiver | Energy buffer |

---

## Summary

| Component | Value | Purpose |
|-----------|-------|----------|
| R1 | 470 Ω | Base resistor for the 2N2222A |
| R2 | 37 Ω | LED current limiting |
| R4 | 10 kΩ | Base pull-down |
| R6 | 100 Ω | Receiver supply filter |
