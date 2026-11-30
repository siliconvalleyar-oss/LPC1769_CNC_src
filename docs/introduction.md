# LPC1769 CNC/Pick-and-Place Firmware

## Overview

This project is a CNC controller firmware based on the **NXP LPC1769** microcontroller (ARM Cortex-M3),
designed to control a 5-pololu stepper motor configuration. The system is fully convertible between
CNC mode and Pick-and-Place (PnP) mode, making it suitable for both printed circuit board assembly
and general CNC machining operations.

## Features

- **5 Pololu Stepper Controllers**: Independent control of 5 stepper drivers (A4988, DRV8825, etc.)
- **CNC Mode**: Standard 3-axis (X, Y, Z) CNC machine control
- **Pick-and-Place Mode**: Convertible to component placement mode for PCB assembly
- **NC File Reader**: Parse G-code/NC files extracting movement paths and component positions
- **Component Position Extraction**: Automatically identify and extract component placement data
- **Professional C++ Structure**: Modern C++11 code with clean separation of concerns
- **lcpxpresso/GCC ARM Build**: Compatible with lcpxpresso and arm-none-eabi-g++ toolchain
- **Makefile-Based Build**: Simple `make` build system similar to Smoothieware patterns
- **SD Card Support**: Ready for NC file loading from SD card
- **LPC21isp Flashing**: Ready for LPC1769 firmware flashing

## Hardware Target

- **Microcontroller**: NXP LPC1769 (ARM Cortex-M3)
- **Stepper Drivers**: 5 x Pololu A4988/DRV8825 or similar
- **Spindle/Laser**: PWM control capable
- **SD Card**: SPI interface for NC file storage
- **User Interface**: UART serial console
- **Power**: 5V logic, appropriate motor voltage

## Architecture

The firmware is organized into four main modules:

1. **NC Parser** (`src/nc_parser.cpp/.h`): Reads and interprets NC/G-code files,
   extracts movement points and component placement information.

2. **Pololu Controller** (`src/pololu_controller.cpp/.h`): Controls individual
   Pololu stepper motor drivers with configurable steps/mm, speed, and acceleration.

3. **Arm Controller** (`src/arm_controller.cpp/.h`): Manages pick-and-place operations,
   including component pickup, placement, and mode switching between CNC and PnP.

4. **Main Entry** (`src/main.cpp`): Program entry point demonstrating NC file parsing
   and mode conversion workflow.

## Mode Conversion

The system supports switching between two modes:

- **CNC Mode** (`arm.set_mode(false)`): Standard CNC machining operations,
  linear moves, arcs, etc.

- **Pick-and-Place Mode** (`arm.set_mode(true)`): Component placement operations,
  moves to component positions, picks up components, places at target locations.

The convertibility is achieved through the `PickPlaceConfig` structure and the
`ArmController::set_mode()` method. In PnP mode, the arm moves to component
positions extracted from NC files, performs pick/place cycles, and can return
to CNC mode for continuous toolpath operations.

## Building

See `docs/build.md` for build instructions.

## File Structure

```
lpc1769/
├── Makefile              # Build system (GCC ARM / lcpxpresso)
├── include/              # C++ header files
│   ├── nc_parser.h       # NC file parser
│   ├── pololu_controller.h  # 5 pololu stepper controllers
│   ├── arm_controller.h  # Pick-and-place arm controller
│   └── config.h          # Configuration constants and defaults
├── src/                  # C++ source files
│   ├── main.cpp          # Program entry point
│   ├── nc_parser.cpp     # NC file parsing implementation
│   ├── pololu_controller.cpp  # Pololu controller implementation
│   └── arm_controller.cpp  # Arm controller implementation
├── docs/                 # Markdown documentation
│   ├── introduction.md   # This file
│   ├── nc_parser.md      # NC parser documentation
│   ├── pololu_controller.md  # Pololu controller documentation
│   ├── arm_controller.md # Arm controller documentation
│   └── build.md          # Build instructions
└── config/               # Configuration files (optional)
```

## Related Projects

This project draws inspiration and patterns from:

- **Smoothieware** (Smoothieware/src/makefile): LPC1768/LPC1769 makefile build system,
  CNC mode configuration, module exclusion patterns
- **Marlin Firmware** (Marlin/platformio.ini): PlatformIO configuration, G-code parsing
  patterns, feature system
- **5-pololu CNC configurations**: Stepper driver setup patterns

## License

This project is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program. If not, see <http://www.gnu.org/licenses/>.