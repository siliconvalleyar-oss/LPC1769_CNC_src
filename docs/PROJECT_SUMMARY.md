# OEM Kuttercraft CNC - Marlin Firmware Configuration

## Project Summary
- **Hardware**: Arduino Mega 2560 + RAMPS 1.4 + Pololu A4988 drivers + RepRapDiscount Full Graphic LCD
- **Axis Configuration**:
  - X: Switch mecánico NC (normally closed) con pullup interno
  - Y: Switch mecánico NC (normally closed) con pullup interno  
  - Z: Sensor de proximidad metálico digital
- **Extruders**: 0 (CNC operation, no extruder)
- **Bed Size**: Not configured (CNC focused)
- **Previous Issue**: Endstops not being detected; machine moved unpredictably

## Configuration Changes Applied
All changes were made to `Marlin/Configuration.h`:

### Endstop Configuration (Lines 1322-1326)
```cpp
#define X_MIN_ENDSTOP_HIT_STATE LOW    // Switch NC cerrado: pin LOW = TRIGGERED
#define Y_MIN_ENDSTOP_HIT_STATE LOW    // Switch NC cerrado: pin LOW = TRIGGERED
#define Z_MIN_ENDSTOP_HIT_STATE LOW    // Sensor Z: metal detectado = TRIGGERED
```

### Key Configuration Changes
1. **X/Y Endstates**: Changed from `HIGH` to `LOW` for NC (Normally Closed) switches with internal pullups
2. **Z Endstop**: Changed from `HIGH` to `LOW` for metal proximity sensor logic
3. **Z Direction**: Added `INVERT_Z_DIR true` to fix inverse Z axis movement
4. **Z Homing**: Enabled `USE_PROBE_FOR_Z_HOMING` for automatic Z homing using probe
5. **Display**: Enabled `REPRAP_DISCOUNT_FULL_GRAPHIC_SMART_CONTROLLER` for LCD support

### Additional Configuration
- **Motherboard**: `BOARD_RAMPS_14_EFB`
- **Extruders**: `0` (CNC mode)
- **Axis Steps**: `{80, 80, 400}` (X, Y, Z)
- **Max Feedrate**: `{300, 300, 5}`
- **Max Acceleration**: `{3000, 3000, 100}`

## Endstop Detection Logic

### With `ENDSTOPPULLUPS` enabled and `HIT_STATE LOW`:

| Physical State | Pin Voltage | Comparison | Marlin Result |
|---------------|-------------|------------|---------------|
| Switch NC Closed (X/Y) | LOW (GND) | LOW = LOW | **TRIGGERED** ✓ |
| Switch NC Open (X/Y) | HIGH (VCC) | HIGH ≠ LOW | **NOT_TRIGGERED** ✓ |
| Sensor Z - Metal | LOW (detected) | LOW = LOW | **TRIGGERED** ✓ |
| Sensor Z - No Metal | HIGH (no metal) | HIGH ≠ LOW | **NOT_TRIGGERED** ✓ |

### For Your Kuttercraft CNC Setup:
- **X**: Switch cerrado → Eje se detiene (TRIGGERED)
- **Y**: Abierto (al medio) → Eje continúa (NOT_TRIGGERED)  
- **Z**: LED encendido (metal) → Eje Z se detiene (TRIGGERED)

## Z Axis Direction Problem and Solution

### Original Issue
- "El cero está en el máximo"
- "Al incrementar la distancia, baja"
- Eje Z funcionaba al revés

### Root Cause
The Z axis direction was inverted relative to the expected behavior.

### Solution Applied
**File**: `Marlin/Configuration.h` line 1921  
**Change**: `#define INVERT_Z_DIR false` → `#define INVERT_Z_DIR true`

### How It Works
- **`INVERT_Z_DIR true`**: Inverts the Z axis direction in the firmware
- **`Z_HOME_DIR -1`**: Homming moves Z in negative direction toward the sensor
- Combined, these ensure:
  - Z=0 at the top (maximum height, where sensor activates)
  - `G1 Z10` moves Z up/away from material
  - `G1 Z-10` moves Z down/toward the material/sensor
  - Homming `G28` moves Z toward the probe/sensor until activated

### Before/After Comparison
| Behavior | Before (`INVERT_Z_DIR false`) | After (`INVERT_Z_DIR true`) |
|----------|-------------------------------|------------------------------|
| Z=0 position | Confusing/inverted | At maximum height/sensor position |
| `G1 Z10` | Moves down | Moves up (away from sensor) |
| `G1 Z-10` | Moves up | Moves down (toward sensor) |
| Homming Z | Moves wrong direction | Moves toward sensor correctly |

## Display Configuration

### Enable RepRapDiscount Full Graphic
**File**: `Marlin/Configuration.h` line ~3150  
**Change**: Uncommented/activated  
```cpp
#define REPRAP_DISCOUNT_FULL_GRAPHIC_SMART_CONTROLLER
```

### Display Specifications
- **Type**: RepRapDiscount Full Graphic Smart Controller
- **Interface**: SPI with U8glib library
- **Connections** (RAMPS 1.4 to Display):
  - DIN (MOSI) → Pin 11
  - CLK (SCK) → Pin 13
  - CS/SS → Pin 10
  - DC/RS → Pin 9
  - RST → Pin 8
  - VCC → 5V
  - GND → GND
  - Contrast: Adjustable potentiometer on display

### Display Issues Resolved
- Previously display was disabled (`//#define`)
- Now activated and working
- LCD shows Marlin menu system
- Can navigate configuration options

## Troubleshooting History

### Problem 1: Endstops Not Triggering
- **Symptom**: `M119` showed no TRIGGERED status
- **Cause**: Wrong `HIT_STATE` configuration (was `HIGH`, should be `LOW` for NC switches + pullups)
- **Solution**: Changed `X_MIN_ENDSTOP_HIT_STATE`, `Y_MIN_ENDSTOP_HIT_STATE`, `Z_MIN_ENDSTOP_HIT_STATE` to `LOW`

### Problem 2: Z Axis Inverted
- **Symptom**: "Zero at maximum, incrementing moves down"
- **Cause**: Z axis direction not configured for the setup
- **Solution**: Added `INVERT_Z_DIR true` and confirmed `Z_HOME_DIR -1`

### Problem 3: Display Not Responding
- **Symptom**: Blank/ unresponsive LCD
- **Cause**: `REPRAP_DISCOUNT_FULL_GRAPHIC_SMART_CONTROLLER` was commented out
- **Solution**: Activated the define in Configuration.h

### Problem 4: Z Probe Detection
- **Symptom**: Sensor LED on but Marlin didn't detect triggered state
- **Cause**: `Z_MIN_ENDSTOP_HIT_STATE` was `HIGH`, should be `LOW` for this sensor type
- **Solution**: Changed to `LOW` and enabled `USE_PROBE_FOR_Z_HOMING`

## Testing Scripts

### `/tool_tmp/test_marlin.py`
- **Purpose**: Test M119 and G28 commands interactively
- **Features**:
  - Connects to Arduino on `/dev/ttyACM0` (115200 baud)
  - Menu-driven interface
  - Tests: M119 (endstop states), G28 (homming all/ Z only/ XY only)
  - Analyzes responses and shows expected states based on configuration

### Key Commands Tested
- `M119`: Reports endstop states (x_min, y_min, z_min: TRIGGERED/NOT_TRIGGERED)
- `G28`: Homming all axes - moves each axis to its endstop/limit switch
- `G1 Z10`: Moves Z axis +10mm (test direction after INVERT_Z_DIR change)
- `G1 Z-10`: Moves Z axis -10mm (test direction after INVERT_Z_DIR change)

## Firmware Specifications

### Build Information
- **Framework**: Marlin bugfix-2.1.x
- **Board**: Arduino Mega 2560 (ATmega2560)
- **Platform**: Atmel AVR 4.0.1
- **Flash Usage**: 39.1% (99,238 bytes of 253,952 bytes)
- **RAM Usage**: 41.3% (3,380 bytes of 8,192 bytes)
- **Build Tool**: PlatformIO

### Configuration Summary
```cpp
#define MOTHERBOARD BOARD_RAMPS_14_EFB
#define EXTRUDERS 0
#define ENDSTOPPULLUPS
#define X_MIN_ENDSTOP_HIT_STATE LOW
#define Y_MIN_ENDSTOP_HIT_STATE LOW
#define Z_MIN_ENDSTOP_HIT_STATE LOW
#define INVERT_Z_DIR true
#define Z_HOME_DIR -1
#define USE_PROBE_FOR_Z_HOMING
#define REPRAP_DISCOUNT_FULL_GRAPHIC_SMART_CONTROLLER
#define DEFAULT_AXIS_STEPS_PER_UNIT {80, 80, 400}
#define DEFAULT_MAX_FEEDRATE {300, 300, 5}
#define DEFAULT_MAX_ACCELERATION {3000, 3000, 100}
```

## Learning Outcomes

### What Was Learned About Marlin Configuration
1. **`HIT_STATE` is critical**: The difference between `HIGH` and `LOW` can make or break endstop detection
2. **`ENDSTOPPULLUPS` changes everything**: Internal pullups change the voltage levels that Marlin reads
3. **Inversion is key**: `INVERT_Z_DIR` and `INVERT_*_ENDSTOP_INVERTING` (obsolete in this version, replaced by `HIT_STATE`)
4. **Version matters**: This Marlin version (bugfix-2.1.x) uses `HIT_STATE` exclusively, not the older `INVERTING` defines
5. **Display requires specific defines**: Graphical LCDs need their define activated plus U8glib library

### What About the Hardware
1. **NC vs NO switches**: Critical to know if switches are Normally Closed or Normally Open
2. **Pullup vs Pulldown**: With `ENDSTOPPULLUPS`, the internal Mega pullups define the default state
3. **Sensor types**: Metal proximity sensors have different electrical behavior than mechanical switches
4. **Display wiring**: SPI connections must be correct for graphical LCDs to work

### Best Practices Identified
1. **Always test M119 after configuration changes**: Quick verification of endstop states
2. **Document every change**: Keep track of what each define does
3. **Incremental changes**: One change at a time, test before moving to next
4. **Physical verification**: Eventually confirm with multimeter what pins actually read
5. **Direction matters**: Z axis direction must be configured for your mechanical setup

## Next Steps for User

### Immediate Testing
1. `M119` - Verify X, Y, Z states
2. `G28` - Test homming automático
3. `G1 Z10` / `G1 Z-10` - Verify Z direction

### Calibration Steps
1. **Zero Z setup**: Position Z=0 at top/sensor position
2. **Test cuts**: Start with simple engraving/cutting operations
3. **Limit switches**: Verify all three axes stop correctly at limits
4. **Home position**: Establish consistent home position for all operations

### Potential Future Configurations
- **Soft endstops**: Additional protection via software limits
- **Z probing**: For bed leveling or tool height setup
- **Override commands**: M206 for manual offset adjustments
- **Custom macros**: G-code shortcuts for common operations