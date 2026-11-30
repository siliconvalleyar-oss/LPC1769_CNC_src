# LPC1769 CNC / Pick-and-Place Firmware

Firmware for LPC1769 ARM Cortex-M3 based CNC and Pick-and-Place (PnP) controller.

## Overview

This firmware supports two operational modes:
- **CNC mode**: Continuous toolpath processing (G-code parsing and execution)
- **PnP mode**: Pick-and-Place discrete component placement

## Features

### NC/GCode Parser
- Parses G-code lines and classifies G-code types
- Supports: LINEAR (G0/G1), ARC (G2/G3), DWELL (G4), PLACEMENT (G10), HOME (G28), METRIC/ABSOLUTE modes
- Extracts movement points (X,Y,Z,E,F) and component placement data
- Tracks G-code type counts for analysis

### Arm Controller
- **ControllerMode enum**: `CNC_MODE` / `PNP_MODE`
- **ArmControllerStatus**: Status structure with mode, positions, and initialization state
- **PickPlaceSettings**: Configuration with home/pick/place positions, clearance, heights
- Pololu controller integration for X, Y, Z axis control
- Component cycle: move → pick → place → return home

### Configuration
- `DEFAULT_POLOLU_SETTINGS`: Default settings for 5 Pololu axes (X, Y, Z, A, B)
  - Step pins, direction pins, enable pins
  - Steps per mm, max rate, acceleration, microstepping (16x)
- `DEFAULT_PICK_PLACE_SETTINGS`: Default PnP configuration
  - Home: "0:0:0", Pick: "0:0:10", Place: "10:10:10"
  - Component clearance: 5mm, Pick height: 10mm, Place height: 10mm
  - Convertible to CNC mode: true

### Build
All source files compile to `obj/` directory preserving source structure:
- `obj/main.o`
- `obj/arm_controller.o`
- `obj/pololu_controller.o`

## Files

### Source (`src/`)
- `main.cpp` - Main entry point
- `arm_controller.cpp` - Arm controller implementation
- `pololu_controller.cpp` - Pololu driver interface
- `config.h` - Configuration structures and defaults

### Include (`include/`)
- `nc_parser.h` - NC/GCode parser (inline implementation)
- `arm_controller.h` - Arm controller class and types
- `config.h` - Configuration structures
- `pololu_controller.h` - Pololu controller interface

### Build Artifacts (`obj/`)
- Compiled object files (add to `.gitignore`)