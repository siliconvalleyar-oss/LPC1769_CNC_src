# OEM Kuttercraft CNC - Skills Documentation

## Overview
This document outlines the reusable procedures and skills for configuring, building, and testing the Marlin firmware for the OEM Kuttercraft CNC project. Skills live in the `tool_tmp/` directory and can be referenced by contributors.

## Available Skills

### 1. Firmware Configuration Skills

#### Skill: Configure Endstops for NC Switches
**File**: `tool_tmp/test_marlin.py` (configuration section)  
**Purpose**: Set endstop hit states for normally closed (NC) switches with internal pullups  
**Changes made**:
- `X_MIN_ENDSTOP_HIT_STATE: LOW` - Switch X cerrado = TRIGGERED
- `Y_MIN_ENDSTOP_HIT_STATE: LOW` - Switch Y cerrado = TRIGGERED  
- `Z_MIN_ENDSTOP_HIT_STATE: LOW` - Sensor Z: metal detectado = TRIGGERED

**When to use**: When switches are NC (Normally Closed) and `ENDSTOPPULLUPS` is enabled  
**Test**: Run `M119` - should show TRIGGERED when switches are activated

#### Skill: Fix Z Axis Direction
**File**: `Marlin/Configuration.h` line 1921  
**Purpose**: Fix Z axis where "zero is at maximum and incrementing moves down"  
**Change**: `#define INVERT_Z_DIR false` → `#define INVERT_Z_DIR true`  
**Combined with**: `#define Z_HOME_DIR -1` for correct homming behavior  

**When to use**: When `G1 Z10` moves toward the material/sensor instead of away  
**Test**: 
- `G1 Z10` should move Z up (away from material)
- `G1 Z-10` should move Z down (toward material/sensor)

#### Skill: Enable Z Probe Homing
**File**: `Marlin/Configuration.h` line ~1506  
**Purpose**: Enable Z axis homing using the proximity sensor  
**Change**: `#define USE_PROBE_FOR_Z_HOMING` (activate)  
**Effect**: `G28` will move Z toward the probe/sensor until metal detected

**When to use**: When `G28` should home the Z axis using the probe instead of doing nothing

#### Skill: Enable Display (RepRapDiscount Full Graphic)
**File**: `Marlin/Configuration.h` line ~3150  
**Purpose**: Enable the RepRapDiscount Full Graphic Smart Controller  
**Change**: `#define REPRAP_DISCOUNT_FULL_GRAPHIC_SMART_CONTROLLER` (activate)  
**Effect**: LCD menu system works, contrast adjustable via potenciómetro

**When to use**: When the display was unresponsive or blank

### 2. Build and Upload Skills

#### Skill: Compile Firmware
**Command**: `platformio run`  
**Purpose**: Compile the Marlin firmware  
**Output**: `.pio/build/mega2560/firmware.elf` and `.hex` file  
**Memory**: 41.3% RAM, 39.1% Flash (with display and endstop changes)  
**Location**: `/mnt/disk/src/desktop_src/CNC_Firmware/Marlin/`

#### Skill: Upload Firmware
**Command**: `platformio run --target upload`  
**Purpose**: Upload compiled firmware to Arduino Mega 2560  
**Requirements**: 
- Arduino connected to `/dev/ttyACM0` or `/dev/ttyS0` at 115200 baud
- Bootloader responsive
- `upload_protocol = custom` in platformio.ini

**When board is disconnected**: Compilation succeeds, upload fails gracefully (see `build_upload_script.py`)

#### Skill: Compile and Upload (One-step)
**Command**: `python3 tool_tmp/build_upload_script.py`  
**Purpose**: One-step compile and upload with menu interface  
**Features**:
- Menu-driven interface (options 1-5)
- Automatic port detection
- Handles case when plate is disconnected
- Compiles first, then attempts upload

### 3. Testing Skills

#### Skill: Test Endstops with M119
**Command**: Send `M119` via serial monitor at 115200 baud  
**Expected with current config**:
- `x_min: TRIGGERED` (switch X cerrado)
- `y_min: NOT_TRIGGERED` (switch Y al medio/abierto)  
- `z_min: TRIGGERED` (LED sensor encendido = metal detectado)

**How to test**:
1. Connect Arduino to computer
2. Open serial monitor at 115200 baud
3. Send `M119`
4. Observe endstop states

**Script alternative**: Run `python3 tool_tmp/test_marlin.py` and select option 1

#### Skill: Test Homming with G28
**Command**: Send `G28` via serial monitor  
**Expected behavior**:
- X axis: Moves to X_MIN switch, stops when closed
- Y axis: Moves to Y_MIN switch, stops at appropriate position  
- Z axis: Moves toward proximity sensor, stops when LED encendido (metal detectado)
- **Total time**: ~20 seconds

**Script alternative**: Run `python3 tool_tmp/test_marlin.py` and select option 2

#### Skill: Test Z Axis Direction
**Commands**: 
- `G1 Z10` - Should move Z up (away from material)
- `G1 Z-10` - Should move Z down (toward material/sensor)

**Expected with `INVERT_Z_DIR true`**:
- `G1 Z10` moves Z up
- `G1 Z-10` moves Z down

**Script alternative**: Run `python3 tool_tmp/test_marlin.py` and select option 3 or 4

### 4. Troubleshooting Skills

#### Skill: Diagnose Endstop Issues
**Symptom**: `M119` shows all `NOT_TRIGGERED`  
**Cause**: Wrong `HIT_STATE` configuration  
**Fix**: Ensure `X_MIN_ENDSTOP_HIT_STATE`, `Y_MIN_ENDSTOP_HIT_STATE`, `Z_MIN_ENDSTOP_HIT_STATE` are set to `LOW` for NC switches + pullups

**Symptom**: Z axis moves opposite direction  
**Cause**: `INVERT_Z_DIR` set incorrectly  
**Fix**: Toggle `INVERT_Z_DIR` between `true` and `false`

#### Skill: Fix Display Issues
**Symptom**: LCD blank or unresponsive  
**Cause**: `REPRAP_DISCOUNT_FULL_GRAPHIC_SMART_CONTROLLER` disabled  
**Fix**: Activate `#define REPRAP_DISCOUNT_FULL_GRAPHIC_SMART_CONTROLLER` in Configuration.h

#### Skill: No Serial Response After G28
**Cause**: Marlin is controlling motors during homming, no serial bandwidth  
**Workaround**: Wait 20+ seconds after `G28`, then send `M119` to check endstop states  
**Alternative**: Observe physical axis movement (more reliable than serial)

### 4. Project Files Skills

#### Skill: Navigate Project Structure
**Root directory**: `/mnt/disk/src/desktop_src/CNC_Firmware/`

**Key directories**:
- `Marlin/` - Marlin firmware source + Configuration.h
- `docs/` - Documentation (7 Markdown files)
- `tool_tmp/` - Skills and test scripts
- `.pio/` - PlatformIO build artifacts

**Key files**:
- `Marlin/Configuration.h` - Main configuration (6 changes documented)
- `platformio.ini` - Build configuration
- `Kuttercraft_CNC_Config.zip` - Complete package (docs + scripts + changes)

#### Skill: Manage Documentation
**Zip file**: `Kuttercraft_CNC_Config.zip` (25 Kb)  
**Contains**: 
- 6 Markdown documentation files in `docs/`
- 2 test scripts in `tool_tmp/`
- `modificaciones_txt.txt` with code changes

**To recreate zip**: 
```bash
cd /mnt/disk/src/desktop_src/CNC_Firmware
zip -r Kuttercraft_CNC_Config.zip docs/ tool_tmp/ modificaciones_txt.txt
```

## Skill Application Order

When setting up a fresh OEM Kuttercraft CNC, apply skills in this order:

1. **First**: Configure endstops (Skill 1) - most critical for safety
2. **Second**: Fix Z axis direction (Skill 2) - ensures intuitive movement
3. **Third**: Enable Z probe homing (Skill 3) - for automatic Z zero setup
4. **Fourth**: Enable display (Skill 4) - for user interface
5. **Then**: Test with scripts (Skills 5-7) - verify everything works
6. **Finally**: Document and backup (Skills 8-9) - for future reference

## Contributing New Skills

To add a new skill:
1. Create a new Markdown file in `docs/` or a script in `tool_tmp/`
2. Follow the format of existing skills
3. Document:
   - Purpose of the skill
   - When to use it
   - Changes made to configuration
   - How to test/verify
   - Troubleshooting tips
4. Reference the skill in this README or `PROJECT_SUMMARY.md`

## References

- **Marlin Documentation**: https://marlinfw.org/
- **PlatformIO Docs**: https://docs.platformio.org/
- **RAMPS 1.4 Pinout**: Standard Arduino Mega pin mapping
- **RepRapDiscount Wiki**: https://reprap.org/wiki/RepRapDiscount_Full_Graphic_Smart_Controller

---
*Skills documentation last updated: November 20, 2026*  
*Project: OEM Kuttercraft CNC - Marlin Firmware Configuration*  
*Documentation folder: `/mnt/disk/src/desktop_src/CNC_Firmware/docs/`*