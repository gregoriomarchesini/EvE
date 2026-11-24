# EVE — DIY Robot & Custom PCB

[![ESP32-S3](https://img.shields.io/badge/ESP32--S3-E7352C?style=for-the-badge&logo=espressif&logoColor=white)](https://www.espressif.com/en/products/socs/esp32-s3)
[![KiCad](https://img.shields.io/badge/KiCad-314CB0?style=for-the-badge&logo=kicad&logoColor=white)](https://www.kicad.org/)
[![Ubuntu 22.04](https://img.shields.io/badge/Ubuntu-22.04-E95420?style=for-the-badge&logo=ubuntu&logoColor=white)](https://ubuntu.com/)
![Robotics](https://img.shields.io/badge/Robotics-DIY-00897B?style=for-the-badge)
![Status](https://img.shields.io/badge/PCB-V1%20in%20development-F9A825?style=for-the-badge)

<p align="center">
  <img src="./eve_now.jpeg" alt="EVE robot — current prototype" width="480">
</p>
<p align="center"><em>EVE — current prototype</em></p>

EVE is a small four-motor tracked robot developed as a hands-on project to learn electronics, embedded programming and PCB design. The aim is to understand each design decision and progressively turn a working breadboard prototype into a custom PCB, rather than immediately build a fully integrated controller.

## Hardware

| Component | Quantity | Description |
|---|---:|---|
| Seeed Studio XIAO ESP32-S3 | 1 | Microcontroller module, with Wi-Fi and onboard battery charging |
| L293D motor driver module | 2 | Dual H-bridge motor control |
| DC motors | 4 | Two motors per track |
| HAWK'S WORK LiPo battery | 1 | 1S, 3.7 V nominal, 400 mAh, MX2.0 connector |
| 9 V battery | 1 | Separate motor power supply |
| External SPST switches | 2 | Independent logic and motor power switching |
| Custom PCB | 1 | Carrier board designed in KiCad |

## Version 1: system architecture

The PCB will retain the existing microcontroller and motor driver modules. Two external mechanical switches will be connected through solder-wire pads so they can be mounted on the robot chassis.

```text
3.7 V LiPo (+) ── J1 ── J2 / SW_LOGIC ── XIAO BAT+
9 V battery (+) ─ J3 ── J4 / SW_MOTOR ── Motor power inputs
                                             ├── Right driver ── 2 motors
                                             └── Left driver  ── 2 motors

XIAO GPIO ──────────────────────────────── Driver control inputs

Both battery negatives, XIAO and drivers ── Common GND
```

The diagram is conceptual: the motor driver logic supplies and exact module pinouts still need to be verified. The positive terminals of the two batteries must remain separate.

### Power nets

| Net | Description |
|---|---|
| `VBAT` | Raw LiPo voltage (3.7 V nominal, 4.2 V fully charged) |
| `VBAT_SW` | Switched LiPo supply to XIAO BAT+ |
| `VMOTOR` | Raw 9 V motor battery supply |
| `VMOTOR_SW` | Switched motor supply |
| `GND` | Common electrical reference |
| `3V3` | Regulated 3.3 V supply, where required |
| `VBUS` | USB power, distinct from the battery supplies |

### Connector assignments (proposed)

| Reference | Value | Pin 1 | Pin 2 |
|---|---|---|---|
| J1 | `BATTERY_LIPO` | `VBAT` | `GND` |
| J2 | `SW_LOGIC` | `VBAT` | `VBAT_SW` |
| J3 | `BATTERY_9V` | `VMOTOR` | `GND` |
| J4 | `SW_MOTOR` | `VMOTOR` | `VMOTOR_SW` |

J1 polarity and the exact mating connector footprint must be verified physically. J2 and J4 are intended for remote switches, not for connecting power to ground.

## Development environment

- Ubuntu 22.04
- KiCad (AppImage)
- KiCad Schematic Editor and PCB Editor
- Git for revision control (recommended)

Suggested repository structure:

```text
EVE/
├── README.md
├── eve_now.png        # Current prototype photograph
├── hardware/          # KiCad project, schematic and PCB
├── libraries/         # Project-specific symbols and footprints
├── datasheets/        # Component documentation
├── firmware/          # ESP32 control software
├── mechanical/        # Robot chassis and CAD files
└── manufacturing/     # Gerbers, drill files and BOM
```

## Development log — 24 November 2026

### Completed / explored

- Created the initial battery connector schematic.
- Learned the difference between symbols, footprints, pins, pads, nets and power symbols.
- Added the XIAO ESP32-S3 SMD symbol, including its underside battery pads.
- Designed the external switch interface and assigned a solder-wire footprint.
- Explored footprint filtering, wire cross-sectional area, AWG, drill sizes, annular rings and strain relief.
- Discussed P-channel MOSFET high-side switching and pull-up resistors; deferred this approach to a future revision.
- Decided to use two separate batteries and two independent mechanical switches for version 1.

### Next session

- [ ] Confirm the second battery and switch interfaces are present in the schematic.
- [ ] Inspect the available L293D symbol and determine whether it represents the chip or the complete module.
- [ ] Verify the motor driver module pinout, footprint, logic supply and motor supply requirements.
- [ ] Connect the ESP32 GPIO signals to both motor drivers, following the working prototype wiring.
- [ ] Add motor output interfaces and confirm common ground connections.
- [ ] Study decoupling capacitors and motor-induced electrical noise.
- [ ] Run electrical rule checks (ERC).

## Before manufacturing

- [ ] Verify battery connector type, polarity and footprint against the actual mating hardware.
- [ ] Verify XIAO underside pad numbering, mounting method and soldering access.
- [ ] Check motor rated voltage, startup and stall currents, driver current limits and battery discharge capability.
- [ ] Check whether the 9 V battery can supply four motors without excessive voltage sag.
- [ ] Check switch DC current ratings, wire sizes, solder pad dimensions and trace widths.
- [ ] Verify driver behavior during power-up and when either supply is off; avoid unintended motor movement and back-powering.
- [ ] Verify USB charging and battery-switch behavior, as well as LiPo protection requirements.
- [ ] Complete PCB placement, routing, ground plane and design rule checks (DRC).
- [ ] Inspect the 3D model and mechanical clearances before exporting manufacturing files.

## Future improvements

- P-channel MOSFET high-side power switching with a low-current external switch.
- Improved power protection and filtering.
- Integration of motor driver ICs directly onto the PCB.
- More compact power architecture and improved battery management.

## References

- [Seeed Studio XIAO ESP32-S3 documentation](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/)
- [KiCad documentation](https://docs.kicad.org/)

## Project status

**Version 1 — schematic design in progress.** The breadboard prototype has operated successfully, but the custom PCB has not yet been electrically validated or manufactured.
