# EVE — Wi-Fi tracked robot

[![Arduino](https://img.shields.io/badge/Arduino-00979D?style=for-the-badge&logo=arduino&logoColor=white)](firmware/eve.ino)
[![KiCad](https://img.shields.io/badge/KiCad-314CB0?style=for-the-badge&logo=kicad&logoColor=white)](schematics/eve_v2.kicad_pro)
[![FreeCAD](https://img.shields.io/badge/FreeCAD-CB0D0D?style=for-the-badge&logo=freecad&logoColor=white)](stl/)

EVE is a four-motor tracked robot built around a Seeed Studio XIAO ESP32-S3. It hosts its own Wi-Fi network for browser-based driving and displays animated eyes on a 128 × 64 OLED.

<img src="assets/eve_now.jpeg" alt="EVE tracked robot prototype" width="360">

## Hardware

The working prototype uses two L293D dual H-bridge modules to drive two motors per track. A separate 1S LiPo powers the controller. The custom carrier PCB is under development and still needs electrical validation before fabrication.

<img src="assets/3dview.png" alt="3D rendering of the EVE carrier PCB" width="600">

- [Schematic (PDF)](schematics/schematics.pdf) · [Editable KiCad project](schematics/eve_v2.kicad_pro)
- [PCB layout review (PDF)](schematics/EVE-layout-review.pdf) · [Mechanical fit check (PDF)](schematics/EVE-fit-check.pdf)
- [Printable chassis parts (STL)](stl/)

## OLED expressions

The [Arduino sketch](firmware/eve.ino) cycles through ten expressions. The preview shows one frame of each, in firmware order.

![OLED faces in two rows, from left to right. Top row shows neutral, happy, sad, angry, and winking eyes. Bottom row shows love, amazement, crying, disgust, and boredom.](assets/oled-faces.png)
