# LPC1769 CNC/Pick-and-Place Firmware - TODO

## Build System
- [ ] Fix Makefile for lcpxpresso/GCC ARM integration
- [ ] Add proper newlib specifications for freestanding mode
- [ ] Configure mbed OS or Arduino LPC176x framework
- [ ] Test `make clean && make` build flow
- [ ] Verify `make flash` with lpc21isp

## NC Parser
- [ ] Complete NC/G-code parsing (G0-G3, G1, units, components)
- [ ] Implement X/Y/Z/E coordinate extraction
- [ ] Add component placement detection (R, T, S parameters)
- [ ] Test with various NC file formats

## Pololu Controllers (5 axes)
- [ ] Implement step pulse generation for LPC1769 GPIO
- [ ] Configure microstepping (1, 2, 4, 8, 16, 32)
- [ ] Set steps-per-mm for each axis (X, Y, Z, A, B)
- [ ] Implement speed/acceleration control
- [ ] Add home_axes() functionality

## Arm Controller (PnP/CNC Convertibility)
- [ ] Complete mode switching (set_mode true/false)
- [ ] Implement component pickup/place cycle
- [ ] Implement move_to_component() with clearance logic
- [ ] Implement pick_component() and place_component()
- [ ] Add complete cycle_component() workflow

## Code Integration
- [ ] Fix namespace issues (CNC:: vs ::)
- [ ] Fix struct name typos (PoloruConfig -> PololuConfig)
- [ ] Fix string/iostream newlib compatibility
- [ ] Minimize C++ stdlib dependencies for freestanding mode
- [ ] Replace std::string with C-style strings where needed

## Documentation
- [ ] Write introduction.md (project overview)
- [ ] Write nc_parser.md (parsing API, format support)
- [ ] Write pololu_controller.md (driver interface, timing)
- [ ] Write arm_controller.md (mode conversion, workflows)
- [ ] Write build.md (prerequisites, targets, flashing)
- [ ] Update TODO.md progress tracking

## Hardware Integration (LPC1769)
- [ ] Configure GPIO pins for step/dir/enable
- [ ] Implement timer-based step generation (recommended)
- [ ] Add real Pololu driver initialization
- [ ] Add SD card NC file reading
- [ ] Add display/UI integration (optional)

## Testing
- [ ] Create test NC files for parsing
- [ ] Test component position extraction
- [ ] Test mode switching behavior
- [ ] Verify Makefile targets (all, clean, flash, debug)

## Future Features
- [ ] SD card NC file loading
- [ ] Display/UI integration (TFT, LCD)
- [ ] Real pick/place mechanism (vacuum/solenoid)
- [ ] Camera-based component detection
- [ ] G-code sender communication protocol