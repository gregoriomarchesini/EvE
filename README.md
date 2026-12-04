# EVE — Wi-Fi tracked robot

[![Arduino](https://img.shields.io/badge/Arduino-00979D?style=for-the-badge&logo=arduino&logoColor=white)](firmware/eve.ino)
[![KiCad](https://img.shields.io/badge/KiCad-314CB0?style=for-the-badge&logo=kicad&logoColor=white)](schematics/eve_v2.kicad_pro)
[![FreeCAD](https://img.shields.io/badge/FreeCAD-CB0D0D?style=for-the-badge&logo=freecad&logoColor=white)](stl/)

EVE is a four-motor tracked robot built around a Seeed Studio XIAO ESP32-S3. It hosts its own Wi-Fi network for browser-based driving and displays animated eyes on a 128 × 64 OLED.

**Prototype parts**

- **Controller and display** — Seeed Studio XIAO ESP32-S3 and a 128 × 64 SSD1306 OLED connected over I²C.
- **Drivetrain** — Four DC motors, two per track, controlled by two L293D dual H-bridge modules.
- **Power** — A 3.7 V single-cell LiPo for the controller and a separate 9 V battery for the motors.

<img src="assets/eve_now.jpeg" alt="EVE tracked robot prototype" width="360">

## How the prototype works

```mermaid
flowchart TD
    browser["Browser controls"] -->|Wi-Fi| controller["XIAO ESP32-S3"]
    controller -->|I²C| oled["OLED eyes"]
    controller -->|GPIO / PWM| left["Left L293D driver"]
    controller -->|GPIO / PWM| right["Right L293D driver"]
    left --> leftTrack["Left track · 2 motors"]
    right --> rightTrack["Right track · 2 motors"]
```

## Carrier PCB and schematic

The custom carrier PCB is under development and still needs electrical validation before fabrication.

<img src="assets/3dview.png" alt="3D rendering of the EVE carrier PCB" width="600">

<a href="schematics/schematics.pdf"><img src="assets/schematic-preview.png" alt="EVE carrier board schematic. Open the PDF to zoom in on components and connections." width="600"></a>

- [Schematic (PDF)](schematics/schematics.pdf) · [Editable KiCad project](schematics/eve_v2.kicad_pro)
- [PCB layout review (PDF)](schematics/EVE-layout-review.pdf) · [Mechanical fit check (PDF)](schematics/EVE-fit-check.pdf)
- [Printable chassis parts (STL)](stl/)

## OLED expressions

The [Arduino sketch](firmware/eve.ino) cycles through ten expressions. The preview shows one frame of each, in firmware order.

![OLED faces in two rows, from left to right. Top row shows neutral, happy, sad, angry, and winking eyes. Bottom row shows love, amazement, crying, disgust, and boredom.](assets/oled-faces.png)
