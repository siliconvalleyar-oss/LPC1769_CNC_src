# OEM Kuttercraft CNC - Z Axis Direction Configuration

## Problem: Z Axis Inverted

### Original Issue
- **"El cero está en el máximo"**
- **"Al incrementar la distancia, baja"**
- Eje Z funcionaba al revés: cuando decías "mover 10mm hacia arriba", el eje se movía hacia abajo, y viceversa.

### Root Cause Analysis
The Z axis direction was not configured correctly for this CNC setup. The Marlin firmware needed to know which direction is "up" and "down" relative to the mechanical setup and sensor position.

### Root Cause
`INVERT_Z_DIR` was set to `false`, but the physical setup required `true` to have intuitive Z control.

### Solution Applied

**File**: `Marlin/Configuration.h` line 1921  
**Change**: `#define INVERT_Z_DIR false` → `#define INVERT_Z_DIR true`

### How `INVERT_Z_DIR` Works

In Marlin, `INVERT_Z_DIR` controls the relationship between:
- G-code commands (G1 Z10, G1 Z-10)
- Home position (Z=0)
- Sensor activation (when probe triggers)

**With `INVERT_Z_DIR = true` (current configuration):**
- `G1 Z10` → Z axis moves **+10mm** (away from the material/sensor)
- `G1 Z-10` → Z axis moves **-10mm** (toward the material/sensor)
- Z=0 position is at the **maximum height** (where the sensor activates)
- Homming `G28` moves Z toward the sensor/stop

**With `INVERT_Z_DIR = false` (original/incorrect):**
- `G1 Z10` → Z moves **-10mm** (toward sensor/material)
- `G1 Z-10` → Z moves **+10mm** (away from sensor/material)
- Z=0 position at minimum height
- Counterintuitive for CNC operation

### Why This Matters for CNC

In CNC routing/milling:
- **Positive Z** typically means **away from the workpiece** (tool lifting)
- **Negative Z** means **toward the workpiece** (tool descending for cut)
- Having `INVERT_Z_DIR correct` ensures:
  - `G10 L2 P1 Z0` (set Z position) works intuitively
  - `M0 Z0` (set Z home) puts Z at the top/safe position
  - Probe-based homing `G28 Z` works correctly

### Combined With `Z_HOME_DIR -1`

This define works together with `INVERT_Z_DIR true`:

| Define | Value | Effect |
|--------|-------|--------|
| `INVERT_Z_DIR` | `true` | Inverts direction sense |
| `Z_HOME_DIR` | `-1` | Homming moves Z toward negative direction (toward sensor) |

**Combined Effect**: 
- Z homing moves the axis toward the probe/sensor in the correct direction
- When the sensor triggers (metal detected), Z stops at proper zero position
- After homming, Z=0 is at the top/maximum height where the sensor activates

### Before/After Comparison

| Behavior | Before (`INVERT_Z_DIR false`) | After (`INVERT_Z_DIR true`) |
|--------|-------------------------------|------------------------------|
| `G1 Z10` | Z moves down/toward material | Z moves up/away from material |
| `G1 Z-10` | Z moves up/away from material | Z moves down/toward material |
| Z=0 position | At minimum height | At maximum height/sensor position |
| `G28` homing Z | Moves wrong direction | Moves toward sensor correctly |
| Intuition | Counterintuitive for CNC | Intuitive for CNC operations |

### How to Verify the Fix

#### 1. Test G1 Z10 Movement
**Command**: `G1 Z10`  
**Expected**: Z axis moves **up** (away from where the sensor/material is)  
**If opposite**: `INVERT_Z_DIR` should be `false` (toggle it)

#### 2. Test G1 Z-10 Movement
**Command**: `G1 Z-10`  
**Expected**: Z axis moves **down** (toward the sensor/material)  
**If opposite**: `INVERT_Z_DIR` should be `true` (toggle it)

#### 3. Test G28 (Homing)
**Command**: `G28`  
**Expected**: 
- X/Y move to their endstop switches
- Z moves toward the probe/sensor
- Z stops when LED encendido (metal detected)
- After homming, Z=0 at top maximum

#### 4. Check Current Position
**Command**: `M114`  
**Expected**: Shows current XYZ positions  
After homming Z should show Z=0 (or near 0) at the top position

### Wiring/Sensor Considerations

The Z axis direction also relates to your sensor setup:

**With Metal Proximity Sensor (LED encendido = metal detectado):**
- Sensor activates when metal is NEAR
- Z homing moves Z DOWN toward the metal
- Once detected, Z=0 is established at that position
- `INVERT_Z_DIR true` ensures this movement is in the "negative" direction as far as Marlin is concerned, but physically moves toward the sensor

### Common Mistakes Fixed

| Mistake | Symptom | Fix |
|---------|-----------|-----|
| `INVERT_Z_DIR` not set | Z moves opposite of expectations | Set to `true` for CNC setup |
| `Z_HOME_DIR` wrong | Homming goes away from sensor | Set to `-1` for sensor-activated homing |
| Both wrong | Complete confusion of Z direction | Set both as documented |
| Neither set | Default behavior (varies by Marlin version) | Apply documented configuration |

### Checking Your Specific Setup

For your OEM Kuttercraft CNC with:
- **Proximity sensor Z**: LED encendido = metal detectado
- **Mechanical limits**: X/Y switches NC
- **Desired operation**: CNC routing/milling

**The configuration `INVERT_Z_DIR true` + `Z_HOME_DIR -1` is correct because**:

1. **Sensor activates when metal is near** → Z homing must move toward sensor
2. **CNC convention** → Z=0 at top, positive moves up (away)
3. **Both defines together** → Ensure consistent behavior between manual moves and homming

### Alternative Configurations

This configuration assumes your specific setup. If you have different mechanics:

| If you want... | Then set... |
|---------------|------------|
| Z=0 at bottom, positive moves down | `INVERT_Z_DIR false`, `Z_HOME_DIR -1` |
| `G1 Z10` moves toward tool changer | Check your specific mechanical layout |
| Custom homming behavior | Consult Marlin documentation for your delta/polar/other kinematics |

### Verification After This Fix

The firmware upload (99,238 bytes, 39.1% Flash) included this change. To verify it's working:

1. **Upload completed** ✓
2. **Test G1 Z10** - Should move Z up
3. **Test G1 Z-10** - Should move Z down  
4. **Test G28** - Should home Z toward sensor
5. **Test M114** - Check Z position shows correctly

If any test shows opposite behavior, toggle `INVERT_Z_DIR` between `true` and `false` and re-upload.

### Related Configuration Items

Ensure these are also correctly set for best results:

| Define | Current Value | Purpose |
|--------|--------------|---------|
| `Z_MIN_ENDSTOP_HIT_STATE` | `LOW` | Sensor: metal = TRIGGERED |
| `USE_PROBE_FOR_Z_HOMING` | `ACTIVADO` | G28 Z uses probe |
| `Z_MIN_PROBE_USES_Z_MIN_ENDSTOP_PIN` | (depends on wiring) | Maps probe to Z min pin |
| `Z_CLEARANCE_DEPLOY_PROBE` | `10` | How far Z moves to deploy probe |

### Quick Test Sequence

After uploading firmware with `INVERT_Z_DIR true`:

1. `M119` - Check Z min state
2. `G28` - Home all axes (watch Z move toward sensor)
3. `G1 Z10` - Should move Z up
4. `G1 Z-10` - Should move Z down  
5. `M114` - Check positions show Z=0 after homming

If any step shows opposite behavior, the `INVERT_Z_DIR` define may need toggling, but the current configuration (`true`) is documented as correct for this Kuttercraft CNC setup based on the problem description "zero at maximum, incrementing moves down."