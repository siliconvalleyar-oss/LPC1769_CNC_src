# Build Instructions

## Prerequisites

### Software Requirements

1. **GCC ARM Cross-Compiler** (lcpxpresso compatible)
   ```bash
   # Debian/Ubuntu
   sudo apt-get install gcc-arm-none-eabi
   
   # Or download from launchpad.net
   # https://launchpad.net/gcc-arm-embedded
   ```

2. **Make Build Tool**
   ```bash
   # Debian/Ubuntu
   sudo apt-get install make
   
   # CentOS/RHEL
   sudo yum install make
   ```

3. **LPC21ISP for Flashing** (optional, for LPC1769)
   ```bash
   # Debian/Ubuntu
   sudo apt-get install lpc21isp
   
   # Or compile from source:
   # https://github.com/openshwprojects/lpc21isp
   ```

4. **Optional: Serial Terminal**
   - `minicom`, `screen`, or `putty` for LPC1769 console communication
   - Default baud rate: 9600

### Directory Structure

```
lpc1769/
├── Makefile
├── include/
│   ├── nc_parser.h
│   ├── pololu_controller.h
│   ├── arm_controller.h
│   └── config.h
├── src/
│   ├── main.cpp
│   ├── nc_parser.cpp
│   ├── pololu_controller.cpp
│   └── arm_controller.cpp
└── docs/
    ├── introduction.md
    ├── nc_parser.md
    ├── pololu_controller.md
    ├── arm_controller.md
    └── build.md
```

## Building the Project

### Step 1: Navigate to Project Directory

```bash
cd /home/bee/src/CNC/lpc1769
```

### Step 2: Run Make

```bash
make
```

**Expected output:**
```
Build complete: build/cnc_pickplace.elf
```

### Step 3: Verify Build Artifacts

```bash
ls -la build/
# Should show: cnc_pickplace.elf, and possibly .hex, .bin files
```

## Build Configuration

### Makefile Variables

The Makefile supports several configurable variables:

| Variable | Default | Description |
|----------|---------|-------------|
| `BUILD_TYPE` | `Checked` | Build type: Checked (recommended), Release, Debug |
| `PROJECT` | `cnc_pickplace` | Output binary name |
| `DEVICE` | `lpc1769` | Target device (affects compiler flags) |

### Changing Build Type

```bash
# Release mode (optimizations only)
make BUILD_TYPE=Release

# Debug mode (no optimizations, debug info)
make BUILD_TYPE=Debug
```

### Clean Build

```bash
make clean
# Removes build/ directory and object files

# Then rebuild
make
```

## Flashing to LPC1769

### Connect LPC1769

1. Connect LPC1769 to host PC via USB (or UART/Serial)
2. Ensure proper drivers are installed
3. Identify the serial port (e.g., `/dev/ttyUSB0`, `/dev/ttyACM0`)

### Flash Firmware

```bash
make flash
```

**What this does:**
1. Builds the ELF binary (if not already built)
2. Copies elf to `build/cnc_pickplace_lastupload.elf`
3. Runs `lpc21isp` to flash the firmware

**Manual lpc21isp command:**
```bash
lpc21build/cnc_pickplace.elf /dev/ttyUSB0 115200 12000
```

### Flash with Specific Port

```bash
# Specify different serial port
make flash CONSOLE=/dev/ttyACM0

# Or override directly in Makefile
```

### Verify Flashing

After flashing, open serial terminal to verify communication:

```bash
minicom -D /dev/ttyUSB0 -b 9600
# Or
screen /dev/ttyUSB0 9600
```

The firmware should output startup messages (currently prints at startup via `main()`).

### Alternative: DFU Mode (if supported)

```bash
make dfu
```

## Debugging

### GDB Debug Session

```bash
make debug
```

**This starts arm-none-eabi-gdb** with the ELF file and connects to the serial port.

### Manual GDB Usage

```bash
arm-none-eabi-gdb build/cnc_pickplace.elf
(gdb) target remote /dev/ttyUSB0
(gdb) continue
```

### Serial Monitor

```bash
# Using minicom
make console
# or manually:
minicom -D /dev/ttyUSB0 -b 9600

# Using screen
screen /dev/ttyUSB0 9600
```

## Project Customization

### Adding More Pololu Controllers

To add more than 5 axes, modify:

1. `config.h`: Update `NUM_POLOLU_CONTROLLERS` constexpr
2. `DEFAULT_POLOLU_SETTINGS`: Add more entries
3. `main.cpp`: Add more `PoloruController` initializations
4. `pololu_controller.h`: Adjust API if needed

### Changing Pin Assignments

Modify the `PoloruConfig` structures in `main.cpp` or initialize from config:

```cpp
PoloruConfig custom_config{
    .name = "pololu_custom",
    .step_pin = 17,    // Different GPIO pin
    .dir_pin = 18,
    .enable_pin = 19,
    .steps_per_mm = 80.0F,
    .microsteps = 16.0F
};
poloru_controller.init(custom_config, 0);
```

### Adjusting Steps per mm

Steps per mm depends on your motor/lead-screw configuration:

| Configuration | Typical steps/mm |
|--------------|-----------------|
| 200 step motor, 1/16 microstepping, 20mm lead screw | 80.0 |
| 200 step motor, 1/8 microstepping, 20mm lead screw | 40.0 |
| 200 step motor, 1/16 microstepping, 10mm lead screw | 160.0 |
| 400 step motor, 1/16 microstepping, 20mm lead screw | 160.0 |

Update `steps_per_mm` in the `PoloruConfig` initialization.

### Adjusting Maximum Speed and Acceleration

- `max_rate_mm_sec`: Typical values 5-20 mm/sec for CNC, slower for PnP precision
- `acceleration_mm_sec2`: Typical values 50-200 mm/s^2

Change these in the `PoloruConfig` initialization to match your mechanical setup.

## Troubleshooting

### Common Issues

1. **`make: arm-none-eabi-g++: Command not found`**
   - Install: `sudo apt-get install gcc-arm-none-eabi`
   - Or use PlatformIO with ARM framework

2. **`make: lpc21isp: Command not found`**
   - Install: `sudo apt-get install lpc21isp`
   - Or flash manually via other methods (JTAG, USB bootloader)

3. **Binary builds but doesn't run on LPC1769**
   - Check pin assignments match your hardware
   - Verify motor supply voltage is connected
   - Ensure proper GPIO initialization in real implementation

4. **Motors hum but don't move**
   - Check step/dir pin connections
   - Verify microstepping settings match driver jumpers
   - Ensure enable pin logic is correct (active-low/active-high)

5. **NC file parsing errors**
   - Verify G-code format is supported (see nc_parser.md)
   - Check for unexpected G-code commands
   - Ensure X,Y,Z parameters are present

### Debug Builds

For debugging, use the `Checked` or `Debug` build type:

```bash
make BUILD_TYPE=Debug
```

Debug builds include:
- Debug symbols (`-g3`)
- More verbose output
- Additional runtime checks

## Project Extensions

### Adding SD Card Support

The framework is ready for SD card NC file loading. To add:

1. Include SdFat library in your build
2. Add SD card initialization code in `main.cpp`
3. Read NC files from `/sd/` directory
4. Update `main.cpp` to accept file path or list files

### Adding Display/UI

The current implementation uses serial console for I/O. To add a display:

1. Add LCD/SPI display driver
2. Implement UI functions in `arm_controller.cpp`
3. Parse NC files from SD card and display preview
4. Add button/encoder controls for mode selection

### Adding Real GPIO Control

The current `pololu_controller.cpp` has stub implementations (`(void)steps;` etc.).
To make it functional for real LPC1769 hardware:

1. Add LPC1769 GPIO header/implementation
2. Implement step pulse generation with proper timing
3. Add timer-based step generation (recommended for smooth operation)
4. Implement direction control via GPIO
5. Add enable pin control

### Adding Real NC File SD Card Reading

1. Include SdFat library
2. Initialize SPI and CS pin for SD card
3. Add `read_nc_file_from_sd()` function
4. Update `main.cpp` to list/sd card files and parse selected file

### Integrating with Real Pick-and-Place Hardware

1. Add solenoid/vacuum control GPIO
2. Implement gripper open/close logic
3. Add component detection (camera, optical sensors)
4. Update `arm_controller.cpp` with real hardware interaction
5. Add safety limits and collision detection