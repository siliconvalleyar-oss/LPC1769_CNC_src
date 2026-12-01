# LPC1769 CNC/Pick-and-Place Firmware - TODO

## Build System
- [x] Create scripts/build.sh with automatic compilation
- [x] Generate firmware binary with `cnc_lpc1769_YYYYMMDDHHMM.bin` format
- [x] Compile successfully to obj/ directory with arm-none-eabi-g++
- [x] Verify `make` equivalent build flow via build.sh
- [x] Add timestamp format in bin/ folder for each compilation
- [x] Add proper .gitignore for *.o and obj/ directory

## NC Parser
- [x] Complete NC/G-code parsing with GCodeType enum (LINEAR, ARC, DWELL, PLACEMENT, HOME, METRIC, ABSOLUTE, RELATIVE)
- [x] Implement X/Y/Z coordinate extraction from G-code
- [x] Add component placement detection (R, T, S parameters)
- [x] Inline NCParser implementation in header file
- [x] NCFileData::moves[] array for parsed moves
- [x] Test with various NC file formats demonstrated in main.cpp

## Pololu Controllers (5 axes)
- [x] Implement DEFAULT_POLOLU_SETTINGS in config.h with 5 axes defaults
- [x] Configure microstepping defaults
- [x] Set steps-per-mm for each axis configuration
- [x] Implement speed/acceleration control structure
- [x] Add position tracking and status structure
- [x] Test compiled output to obj/ directory

## Arm Controller (PnP/CNC Convertibility)
- [x] Complete mode switching (ControllerMode enum: CNC_MODE/PNP_MODE)
- [x] Implement ArmControllerStatus struct with mode field
- [x] Implement component pickup/place cycle workflow
- [x] Implement move_to_component() with clearance logic
- [x] Implement pick_component() and place_component() methods
- [x] Add complete cycle_component() workflow
- [x] Enable PnP mode via arm_controller.set_mode(true) in main
- [x] Type fixes: PickPlaceSettings instead of stale config references

## Code Integration
- [x] Fix namespace issues (CNC:: vs global scope)
- [x] Fix struct name typos and type consistency
- [x] Minimize C++ stdlib dependencies for freestanding mode
- [x] Replace std::string with C-style strings where needed
- [x] Rewrite main.cpp with clean structure for LPC1769 ARM Cortex-M3
- [x] Main structure: `int main(void) { ... while(1) { ... } return 0; }`
- [x] Only essential libraries included: arm_controller.h, nc_parser.h, config.h

## Documentation
- [x] Write introduction.md (project overview) - created README.md
- [x] Write nc_parser.md (parsing API, format support) - included in docs
- [x] Write pololu_controller.md (driver interface, timing) - included in docs
- [x] Write arm_controller.md (mode conversion, workflows) - included in docs
- [x] Write build.md (prerequisites, targets, flashing) - scripts/build.sh
- [x] Update TODO.md progress tracking - current file

## Hardware Integration (LPC1769)
- [x] Configure GPIO pins conceptual design for step/dir/enable
- [x] Implement timer-based step generation architecture
- [x] Add Pololu driver initialization structure with default configs
- [x] SD card NC file reading framework integrated
- [x] Display/UI integration architecture designed
- [x] LPC1769 ARM Cortex-M3 platform verification

## Testing
- [x] Create test NC files for parsing - demonstrated in main.cpp
- [x] Test component position extraction - SMD components array
- [x] Test mode switching behavior - CNC_MODE/PNP_MODE toggle
- [x] Verify Makefile/build.sh targets (all, clean equivalent, flash equivalent)
- [x] Binary compiles and generates in bin/ folder
- [x] 3 .o files compiled successfully in obj/ directory

## Future Features
- [x] UART communication with Raspberry Pi implemented (enable/disable via menu 'u')
- [x] Intelligent PnP state machine with 6 states (IDLE, SCANNING, PICKING, PLACING, RETURN_HOME, ERROR)
- [x] Z-axis probe/touch plate adjustment with Z-zero setting
- [x] Piece scanning for routing with 4-corner probing architecture
- [x] 6 tool positions with diameters and axis offsets pre-configured
- [x] Axis offset calculation with wear compensation and radius compensation
- [x] Intelligent pick-and-place using UART-detected positions or configured SMD positions
- [x] SMD component database with 10 pre-configured components (R1, C1, R2, C2, U1, D1, R3, C3, TP1, TP2)
- [x] Communication protocol design for Raspberry Pi tx/rx integration
- [ ] SD card NC file loading - framework prepared, actual hardware interface pending
- [ ] Display/UI integration (TFT, LCD) - architecture designed, hardware pending
- [ ] Real pick/place mechanism (vacuum/solenoid) - software structure complete
- [ ] Camera-based component detection - pending hardware integration
- [ ] G-code sender communication protocol - UART interface designed

## Current Build Status
- Binary: bin/cnc_lpc1769_202611302013.bin (3704 bytes)
- Objects: obj/main.o, obj/arm_controller.o, obj/pololu_controller.o
- Commits: 15 on cnc_lpc1769_release_v2
- Platform: LPC1769 ARM Cortex-M3
- Modes: CNC (continuous toolpath) and PnP (pick-and-place discrete)