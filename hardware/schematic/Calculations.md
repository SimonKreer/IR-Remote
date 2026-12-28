# Calculations for Schematic Design

All values are calculated, nothing here has been measured.

## Which resistors are fitted?

The schematic and the component list say R1 = 470 Ω and R2 = 37 Ω. An older version of this documentation used 1.2 kΩ and 76 Ω. One wrongly delivered resistor was replaced during assembly. The values fitted now **have not been measured**, so both cases are calculated.

## LED current

Path: 5 V → R2 → TSAL6200 → 2N2222A → GND

Typical values: supply 5 V, forward voltage V_F = 1.35 V ([TSAL6200 data sheet](https://www.vishay.com/docs/81010/tsal6200.pdf), at 100 mA). V_CE(sat) = 0.2 V is an assumption. The [data sheet of the transistor](https://pf.unikeyic.com/datasheet/c0/fb/11b9/c0fb11b92505fc039e4b3df3da3aa2d5.pdf) only guarantees at most 0.5 V at 500 mA. At 45 mA the real V_F is slightly lower than 1.35 V, so case B is slightly underestimated.

```
I_LED = (5 V - V_F - V_CE(sat)) / R2

Case A: 3.45 V / 37 Ω = 93 mA
Case B: 3.45 V / 76 Ω = 45 mA
```

With tolerances (the supply range is assumed):

| | Supply | V_F | V_CE(sat) | Case A | Case B |
|---|---|---|---|---:|---:|
| Low | 4.75 V | 1.6 V (data sheet maximum) | 0.5 V | 72 mA | 35 mA |
| Typical | 5.0 V | 1.35 V | 0.2 V | 93 mA | 45 mA |
| High | 5.25 V | 1.2 V (assumed) | 0.1 V (assumed) | 107 mA | 52 mA |

The data sheet allows 100 mA continuous and 200 mA peak at 50 % duty cycle and 100 µs pulses. The carrier pulses are shorter than 14 µs with at most 50 % duty cycle, so both cases are allowed for normal sending. In case A the high value would be too much for a continuously lit LED.

## Transistor

Assumptions: GPIO high level 3.3 V, V_BE = 0.7 V.

```
I_B = (3.3 V - 0.7 V) / R1 - 0.7 V / R4
```

| | Case A (R1 = 470 Ω) | Case B (R1 = 1.2 kΩ) |
|---|---:|---:|
| GPIO load | 5.5 mA | 2.2 mA |
| Base current I_B | 5.5 mA | 2.1 mA |
| Required gain I_LED / I_B | 17 | 22 |

The data sheet gives a gain of at least 100 at 150 mA and V_CE = 10 V. In saturation the usable gain is lower, but 17 and 22 leave a good margin. R4 (10 kΩ) keeps the transistor off while the GPIO is not yet configured.

## Power

"While on" is the value during a single carrier pulse. The average is what heats the parts. Example: one NEC frame has 9 ms + 33 × 0.5625 ms = 27.6 ms of bursts in 68.1 ms, and the library sends NEC with a carrier duty cycle of 33 %:

```
average = while on × 0.33 × 27.6 / 68.1 = while on × 0.134
```

| | Case A | Case B |
|---|---:|---:|
| R2 while on | 322 mW | 157 mW |
| R2 average during the 9 ms start burst | 106 mW | 52 mW |
| R2 average over one NEC frame | 43 mW | 21 mW |
| R2 average, same frame sent as raw timing (50 % duty cycle) | 65 mW | 32 mW |
| LED while on | 126 mW | 61 mW |
| Transistor while on | 19 mW | 9 mW |

R2 has size 0603, typically rated for 100 mW. That is enough for sending, but not if the LED stayed on (322 mW in case A). With typical values the LED itself would stay within its limits (160 mW and 100 mA at 25 °C), with high tolerances it would exceed 100 mA. The transistor (limit 625 mW) needs no heat sink.

## Estimated range

The LED emits typically 72 mW/sr at 100 mA (minimum 40). Assuming intensity proportional to current and a receiver like the TSOP38238 with a NEC signal (threshold typically 0.12, at most 0.25 mW/m²):

```
distance = sqrt(I_e / E_min)
```

| | Case A | Case B |
|---|---:|---:|
| LED intensity, typical | 67 mW/sr | 33 mW/sr |
| Range, typical LED and typical receiver | 24 m | 17 m |
| Range, weakest LED and least sensitive receiver | 12 m | 9 m |

The built remote was used from about 20 m away, which fits these values but was not a logged measurement.

The estimate applies in the dark and straight ahead. At ±17° the intensity is half, which gives about 70 % of the range. Halving the current also costs only about 30 % of the range.

## Receiver supply

Planned was a low-pass filter from R6 = 100 Ω and C2 = 100 nF (cutoff frequency 15.9 kHz). **It does not exist on board V1.0**: C2 and C3 are connected in front of R6, not behind it. See [Known issues](../../README.md#known-issues-and-lessons-learned).

With a 4.7 µF capacitor added directly at the receiver:

```
f_c = 1 / (2π × 100 Ω × 4.7 µF) = 339 Hz
```

The receiver draws typically 0.35 mA, so only about 35 mV are lost across R6.

## Capacitors

| Capacitor | Value | Connected to | Purpose |
|---|---|---|---|
| C1 | 100 nF | 5 V | Fast current pulses of the LED |
| C4 | 10 µF | 5 V | Energy buffer for the LED |
| C2 | 100 nF | 3.3 V, before R6 | Decoupling of the 3.3 V line |
| C3 | 10 µF | 3.3 V, before R6 | Energy buffer of the 3.3 V line |

During one 38 kHz pulse (8.8 µs at 33 %) the LED takes 93 mA × 8.8 µs = 0.82 µC. From C4 alone the voltage would drop by about 0.08 V. The real capacitance at 5 V is lower than 10 µF because ceramic capacitors lose capacitance under DC voltage.
