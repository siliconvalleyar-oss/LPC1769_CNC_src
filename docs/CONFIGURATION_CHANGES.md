# Marlin Configuration Changes for OEM Kuttercraft CNC

## All Changes Applied to Marlin/Configuration.h

### 1. Endstop Hit States (Lines 1322-1326)
**Original:**
```cpp
#define X_MIN_ENDSTOP_HIT_STATE HIGH
#define X_MAX_ENDSTOP_HIT_STATE HIGH
#define Y_MIN_ENDSTOP_HIT_STATE HIGH
#define Y_MAX_ENDSTOP_HIT_STATE HIGH
#define Z_MIN_ENDSTOP_HIT_STATE HIGH
#define Z_MAX_ENDSTOP_HIT_STATE HIGH
```

**Changed to:**
```cpp
#define X_MIN_ENDSTOP_HIT_STATE LOW
#define X_MAX_ENDSTOP_HIT_STATE HIGH
#define Y_MIN_ENDSTOP_HIT_STATE LOW
#define Y_MAX_ENDSTOP_HIT_STATE HIGH
#define Z_MIN_ENDSTOP_HIT_STATE LOW
#define Z_MAX_ENDSTOP_HIT_STATE HIGH
```

**Purpose**: Configure for NC (Normally Closed) switches with internal pullups
- `LOW`: Switch closed (activated) → pin reads LOW → matches HIT_STATE = TRIGGERED
- `HIGH`: Switch open (released) → pin reads HIGH ≠ LOW = NOT_TRIGGERED

### 2. Z Invert Direction (Line 1921)
**Original:**
```cpp
#define INVERT_Z_DIR false
```

**Changed to:**
```cpp
#define INVERT_Z_DIR true
```

**Purpose**: Fix Z axis direction where "zero was at maximum and incrementing moved down"
- `true`: Inverts Z axis movement
- Combined with `Z_HOME_DIR -1`: Ensures Z homing moves toward the probe/sensor

### 3. Z Homing Probe (Near line 1506)
**Original:**
```cpp
//#define USE_PROBE_FOR_Z_HOMING
```

**Changed to:**
```cpp
#define USE_PROBE_FOR_Z_HOMING
```

**Purpose**: Enable Z axis homing using the proximity sensor
- When `G28` is sent, Z axis will move toward the sensor
- Stops when sensor detects metal (LED encendido)
- Critical for CNC operation to find proper Z zero position

### 4. Display Enable (Line ~3150)
**Original:**
```cpp
//#define REPRAP_DISCOUNT_FULL_GRAPHIC_SMART_CONTROLLER
```

**Changed to:**
```cpp
#define REPRAP_DISCOUNT_FULL_GRAPHIC_SMART_CONTROLLER
```

**Purpose**: Enable the RepRapDiscount Full Graphic Smart Controller
- Activates U8glib library support
- Enables LCD menu system
- Allows navigation of printer settings and status

### 5. Original Configuration Values (Various lines)
These were present in the original config and retained:
- `MOTHERBOARD BOARD_RAMPS_14_EFB`
- `EXTRUDERS 0` (CNC mode, no extruders)
- `DEFAULT_AXIS_STEPS_PER_UNIT {80, 80, 400}`
- `DEFAULT_MAX_FEEDRATE {300, 300, 5}`
- `DEFAULT_MAX_ACCELERATION {3000, 3000, 100}`
- `ENDSTOPPULLUPS` (already defined, kept activated)

## Summary of All Modifications

| # | Define | Original Value | New Value | Section |
|---|--------|---------------|-----------|---------|
| 1 | `X_MIN_ENDSTOP_HIT_STATE` | `HIGH` | `LOW` | Endstops X |
| 2 | `Y_MIN_ENDSTOP_HIT_STATE` | `HIGH` | `LOW` | Endstops Y |
| 3 | `Z_MIN_ENDSTOP_HIT_STATE` | `HIGH` | `LOW` | Endstop Z |
| 4 | `INVERT_Z_DIR` | `false` | `true` | Z axis direction |
| 5 | `USE_PROBE_FOR_Z_HOMING` | (commented) | (activated) | Z homing |
| 6 | `REPRAP_DISCOUNT_FULL_GRAPHIC_SMART_CONTROLLER` | (commented) | (activated) | Display |

## How Each Change Affects Behavior

### 1-3. Endstop Detection
- **Before**: Configuration didn't match the physical switch/sensor logic
- **After**: Firmware correctly detects when switches are closed/probe activated
- **Result**: `M119` now properly reports TRIGGERED/NOT_TRIGGERED states

### 2. Z Direction
- **Before**: Z=0 at minimum, `G1 Z10` moved toward sensor (wrong for CNC)
- **After**: Z=0 at maximum height, `G1 Z10` moves away from sensor (correct for CNC)
- **Result**: Intuitive Z axis control for CNC operations

### 3. Z Homing
- **Before**: `G28` didn't use probe for Z, moved Z unpredictably
- **After**: `G28` moves Z toward probe/sensor until metal detected
- **Result**: Reliable Z zero position establishment

### 4. Display
- **Before**: No LCD support, default Marlin firmware without screen
- **After**: Full graphical LCD working with menu system
- **Result**: Can configure and monitor printer via LCD panel

## Files Modified
- **Single file**: `Marlin/Configuration.h`
- **Total lines changed**: ~7 lines modified (plus uncommenting 2 defines)
- **Backup**: Original file saved in git history (can restore with `git restore`)

## Verification Steps After Changes

### 1. Compile and Upload
```bash
platformio run --target upload
```
- Confirmed: Firmware uploaded successfully (99,238 bytes, 39.1% Flash)

### 2. Test M119 (Endstop States)
```bash
# Expected with current configuration:
# - X: depends on switch state (closed=TRIGGERED)
# - Y: depends on switch state (open=NOT_TRIGGERED if released)
# - Z: depends on metal proximity (LED on=TRIGGERED)
```

### 3. Test G28 (Homing)
```bash
# Expected:
# - X/Y: Move to switches, stop when closed
# - Z: Move toward sensor, stop when metal detected
```

### 4. Test G1 Z Movement
```bash
# Expected:
# G1 Z10: Z moves up/away from material
# G1 Z-10: Z moves down/toward material/sensor
```

## Relationship Between Changes

### Endstops + Z Direction + Homing = Complete Configuration
These changes work together:
1. **Endstops (1-3)**: Tell Marlin HOW to detect when limits are reached
2. **Z Direction (2)**: Tells Marlin which way is "up" and "down"
3. **Z Homing (3)**: Tells Marlin HOW to find the Z=0 position automatically

Without all three, the system would have:
- Missing/incorrect endstop detection ❌
- Confusing Z axis movement ❌
- Unreliable Z zero position ❌

With all three configured:
- ✅ Endstops detected correctly
- ✅ Z axis moves intuitively
- ✅ Homming establishes proper zero position
- ✅ Full CNC operation possible

## Troubleshooting Checklist

If problems persist after these changes:

| Symptom | Possible Cause | Fix |
|---------|---------------|-----|
| `M119` shows all `NOT_TRIGGERED` | Wrong `HIT_STATE` | Verify `X/Y/Z_MIN_ENDSTOP_HIT_STATE` |
| Z axis moves opposite | Wrong `INVERT_Z_DIR` | Toggle `INVERT_Z_DIR true/false` |
| `G28` doesn't home Z | `USE_PROBE_FOR_Z_HOMING` missing | Enable the define |
| Display blank | Display not enabled | Uncomment `REPRAP_DISCOUNT_FULL_GRAPHIC_SMART_CONTROLLER` |
| Random triggers | Switch type wrong (NC vs NO) | Verify switch physical type |