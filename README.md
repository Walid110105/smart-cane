# Smart Cane — Ultrasonic Obstacle Detection

**Embedded electronics prototype · Polytech Paris-Saclay · May 2026 · team of 3**

A white-cane add-on, built in **May 2026**, that measures the distance to obstacles with an
ultrasonic sensor and warns the user through an acoustic actuator. The project covers the full
product chain: **schematic and PCB design in Altium**, **mechanical integration in
SolidWorks**, **board assembly and soldering**, and **bare-metal C firmware** for an ATmega32A
microcontroller using timers and external interrupts.

<p align="center">
  <img src="hardware/pcb_assembled.jpg" width="420" alt="Assembled PCB">
  &nbsp;
  <img src="docs/media/demo_ultrasonic.gif" width="380" alt="Ultrasonic measurement test">
</p>
<p align="center"><em>Left: the assembled board. Right: distance measurement test on the
EasyAVR7 development board (hand moving above the ultrasonic sensor).</em></p>

## Highlights

- **Custom PCB** designed in Altium Designer: ATmega32A (DIP-40), crystal oscillator,
  4-pin ultrasonic sensor connector, buzzer, push-button, programming header, and
  banana-jack power and test points (5 V, 10 V, 16 V, GND).
- **Enclosure designed in SolidWorks**: the PCB 3D model exported from Altium (STEP) is
  integrated in a housing clamped on the cane shaft.
- **Interrupt-driven firmware in C** (Atmel Studio): hardware-generated trigger pulse,
  50 µs time base and edge-triggered echo measurement — the main loop stays empty.
- **Validated on the bench** with an oscilloscope: 10 µs trigger pulse, echo timing,
  distance read-out on LEDs.

## How it works

```
            Timer1 (fast PWM)                ┌────────────────────┐
  ATmega32A ── OC1A / PD5 ── TRIG ─────────▶ │  Ultrasonic sensor │
            10 µs pulse every 65.5 ms        │                    │
                                             └─────────┬──────────┘
            INT0 / PD2  ◀── ECHO (rising)  ────────────┤
            INT1 / PD3  ◀── ECHO (falling) ────────────┘
            Timer0 (CTC) ── interrupt every 50 µs ── counter
            PORTA ── distance (in 50 µs steps) ── LEDs / alert
```

1. **Trigger** — Timer1 runs in fast-PWM mode 14 (TOP = ICR1) with a 1 µs tick
   (8 MHz / 8). `ICR1 = 65535` gives a 65.5 ms measurement cycle and `OCR1A = 9` a
   10 µs high pulse on OC1A: the trigger is produced **entirely in hardware**, with no
   CPU load and no jitter.
2. **Time base** — Timer0 in CTC mode with `OCR0 = 49` raises an interrupt every
   **50 µs**, which increments a counter.
3. **Echo measurement** — the echo line drives two external interrupts: **INT0 on the
   rising edge** resets the counter, **INT1 on the falling edge** copies it to PORTA.
4. **Distance** — `d = count × 50 µs × 343 m/s ÷ 2 ≈ count × 0.86 cm`, so the 8-bit
   counter covers about **2.2 m**, which matches the useful range of a cane detector.

| Parameter | Register setting | Value |
|---|---|---|
| CPU clock | external crystal | 8 MHz |
| Timer tick | prescaler /8 | 1 µs |
| Trigger pulse width | `OCR1A = 9` | 10 µs |
| Measurement period | `ICR1 = 65535` | 65.5 ms (~15 Hz) |
| Time base | `OCR0 = 49` | 50 µs |
| Distance resolution | 50 µs × c / 2 | ≈ 0.86 cm |
| Full scale (8 bits) | 255 counts | ≈ 2.19 m |

Source code: [`firmware/main.c`](firmware/main.c)

## Hardware

<p align="center">
  <img src="hardware/pcb_layout_altium.jpg" width="640" alt="PCB layout in Altium Designer">
</p>
<p align="center"><em>Two-layer PCB layout in Altium Designer 23 (top layer in red, bottom
layer and ground pour in blue).</em></p>

| Ref. | Function |
|---|---|
| U1 | ATmega32A microcontroller (DIP-40 socket) |
| Y1, C8–C9 | Crystal oscillator |
| P1 | 4-pin ultrasonic sensor connector |
| LS1 | Buzzer (acoustic alert) |
| S1 | Push-button |
| P2 | 2×5 programming header |
| JP5V, JP10V, JP16V, JPmasse | Banana jacks: power supply and test points |
| C1–C11, R1–R6 | Decoupling, filtering and pull-up/bias components |

The prototype board was hand-soldered at the university lab's soldering station.

## Mechanical integration (SolidWorks)

<p align="center">
  <img src="hardware/enclosure_solidworks.jpg" width="330" alt="Enclosure with the PCB, SolidWorks">
  &nbsp;
  <img src="hardware/cane_assembly_solidworks.jpg" width="400" alt="Enclosure mounted on the cane, SolidWorks">
</p>
<p align="center"><em>SolidWorks assembly: the PCB (STEP model exported from Altium) sits in an
enclosure that clamps onto the cane shaft, with the banana jacks and the buzzer accessible.</em></p>

Designing the enclosure around the real 3D model of the board made it possible to check
clearances (connectors, buzzer, DIP socket) and the mounting on the cane before manufacturing.

## My role

Mixed-signal hardware design within a 3-person team: schematic capture and PCB routing,
microcontroller programming in C for real-time obstacle detection, and bench validation of
the prototype to improve noise immunity and power distribution.

## Possible improvements

- Use the Timer1 **input-capture unit (ICP1)** for 1 µs resolution instead of a 50 µs
  software counter (the input noise canceller `ICNC1` is already enabled).
- Map the distance to the **buzzer beep rate** (closer obstacle → faster beeps) instead
  of a binary LED read-out.
- Average several measurements to reject spurious echoes, and add low-power sleep
  between measurements for battery operation.

## Tools

Altium Designer · SolidWorks · Atmel Studio 7 / avr-gcc · ATmega32A · EasyAVR7 development board ·
oscilloscope · soldering station

## Repository structure

```
firmware/main.c              ATmega32A firmware (C)
hardware/pcb_layout_altium.jpg
hardware/pcb_assembled.jpg
hardware/enclosure_solidworks.jpg
hardware/cane_assembly_solidworks.jpg
docs/media/demo_ultrasonic.gif / .mp4
```
