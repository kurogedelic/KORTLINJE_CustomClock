# Hardware and wiring

The IKEA KORTLINJE contains three VK1640 LED drivers (U1, U2 and U4), each with its own CLK and DATA line. This modification replaces the stock controller's display and button control with an ESP32-C3.

## Before starting

You need a KORTLINJE clock, an ESP32-C3 SuperMini or Seeed XIAO ESP32-C3, fine insulated wire, soldering and desoldering tools, and a multimeter.

The physical wiring procedure is based on [kobebeefg's illustrated modification guide](https://github.com/kobebeefg/ikea-clock-lab/blob/main/tutorial/README.md). Refer to its photos for the resistor locations and driver-side solder pads. The reference uses a **XIAO ESP32-C6**, so do not copy its D-pin labels onto a C3.

Unplug all power before soldering or cutting wires. Check your PCB revision and continuity, and avoid feeding external 5 V into a 3V3 pin or GPIO. Keep one USB power source connected at a time and establish a common ground.

## LED signals

Remove the six resistors to isolate the stock display controller. Solder to the VK1640-side pad identified in the reference photos, not the stock-controller side. The original MCU need not be physically removed merely to isolate these six signals.

| Driver | Signal | Resistor | SuperMini GPIO | XIAO ESP32-C3 |
|---|---|---|---:|---|
| U1 | CLK | R1 | 5 | D3 / GPIO5 |
| U1 | DATA | R37 | 6 | D4 / GPIO6 |
| U2 | CLK | R4 | 7 | D5 / GPIO7 |
| U2 | DATA | R12 | 10 | D10 / GPIO10 |
| U4 | CLK | R77 | 20 | D7 / GPIO20 |
| U4 | DATA | R78 | 21 | D6 / GPIO21 |

The firmware's pin maps are in [BoardSuperMini.h](../firmware/KORTLINJE_C3/BoardSuperMini.h) and [BoardXiaoC3.h](../firmware/KORTLINJE_C3/BoardXiaoC3.h).

The reference author also describes replacing D44 with a 1N5408 to address display flicker on their unit. This is a reference-specific workaround, not a mandatory step for every build. Check the driver supply and logic-level compatibility before deciding whether any change is needed.

## Power and buttons

Use a common ground. Verify the board's 5 V supply and the appropriate 5 V input on your ESP32-C3 module before connecting them.

The two groups of four buttons are resistor ladders. To reuse them, follow the reference guide's button-side wiring and original-controller isolation (its TOP-KEY and POWER section). Keep the button supply at 3.3 V and verify the ladder voltage before connecting the ADC inputs. Insulate disconnected controller-side wires.

| Button group | SuperMini GPIO | XIAO ESP32-C3 |
|---|---:|---|
| Rear POWER ladder | 0 | D1 / GPIO3 |
| TOP-KEY ladder | 1 | D2 / GPIO4 |

The XIAO pin map is provided in firmware, but complete hardware validation has not yet been documented.

## Bring-up

1. Check continuity, shorts and power polarity before plugging in.
2. Flash the firmware for the selected board using [the installation guide](INSTALL.md).
3. Verify that all three 14-column display sections and the five side icons work.
4. Test each connected button in calibrate mode, then check Wi-Fi and the web UI.
5. Secure and insulate the wiring before reassembling the case.

The buzzer and indoor sensor are not required for this build. Leave them out of the basic modification; see [experimental hardware notes](HARDWARE-EXPANSION.md) for research that has not yet been verified on the modified clock.

## Display routing

The 42 × 9 matrix has three groups of 14 columns. In the unrotated view, the first group is U4, the middle is U2, and the last is U1. Within a group, columns 0–5 start at RAM bit 125 and step backward by one; each lower row steps back six bits. Columns 6–13 start at bit 71 and step backward by one; each lower row steps back eight bits. The five indicator bits are listed in [LedMatrix.h](../firmware/KORTLINJE_C3/LedMatrix.h). The normal mounting orientation uses a 180° transform.

Physical routing was checked against [kobebeefg/ikea-clock-lab](https://github.com/kobebeefg/ikea-clock-lab). That repository has no overall open-source license; no source files from it are included here. Refer to the original guide for the photos.
