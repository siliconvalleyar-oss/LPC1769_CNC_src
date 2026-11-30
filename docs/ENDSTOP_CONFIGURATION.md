# OEM Kuttercraft CNC - Endstop Configuration

## Configuration Details for X, Y, and Z Endstops

### Current Configuration in `Marlin/Configuration.h`

| Endstop | Define | Value | Physical Meaning |
|---------|--------|-------|-----------------|
| **X Min** | `X_MIN_ENDSTOP_HIT_STATE` | `LOW` | Switch NC cerrado: pin LOW = TRIGGERED |
| **Y Min** | `Y_MIN_ENDSTOP_HIT_STATE` | `LOW` | Switch NC cerrado: pin LOW = TRIGGERED |
| **Z Min** | `Z_MIN_ENDSTOP_HIT_STATE` | `LOW` | Sensor Z: metal detectado = TRIGGERED |

### Why These Values? (The Logic)

The firmware uses a simple comparison: **Is the pin state equal to HIT_STATE?**

- **If YES** → Endstop is TRIGGERED (activated)
- **If NO** → Endstop is NOT_TRIGGERED (not activated)

With `ENDSTOPPULLUPS` activated and `HIT_STATE LOW`:

#### For X and Y Axes (Mechanical Switches NC - Normally Closed)

| Physical Condition | Switch State | Pin Voltage (with pullup) | Pin State vs HIT_STATE (LOW) | Marlin Sees |
|-------------------|-------------|---------------------------|------------------------------|-------------|
| **Switch Closed** (pressed) | Activated | **LOW** (connected to GND) | LOW = LOW | **TRIGGERED** ✓ |
| **Switch Open** (released) | Resting | **HIGH** (pullup to VCC) | HIGH ≠ LOW | **NOT_TRIGGERED** ✓ |

**For Your Kuttercraft CNC:**
- **X**: You reported switch is **CLOSED** → Expected: `TRIGGERED` → Eje se detiene
- **Y**: You reported switch is **AL MEDIO (open)** → Expected: `NOT_TRIGGERED` → Eje continúa

#### For Z Axis (Metal Proximity Sensor)

| Physical Condition | Sensor State | Pin Voltage | Pin State vs HIT_STATE (LOW) | Marlin Sees |
|-------------------|-------------|-------------|------------------------------|-------------|
| **Metal Detected** (LED encendido) | Activated | **LOW** (sensor makes circuit) | LOW = LOW | **TRIGGERED** ✓ |
| **No Metal** (LED apagado) | Resting | **HIGH** (pullup active) | HIGH ≠ LOW | **NOT_TRIGGERED** ✓ |

**For Your Kuttercraft CNC:**
- **Z**: You reported "LED del sensor está encendido" (detecting metal) → Expected: `TRIGGERED` → Eje Z se detiene

### Summary of Expected Behavior

| Eje | User Reported State | Physical Action | Pin State | Marlin Result | Behavior |
|-----|-------------------|----------------|-----------|---------------|----------|
| **X** | Switch CERRADO | Closed/activated | LOW | **TRIGGERED** ✓ | Eje X se detiene |
| **Y** | Al MEDIO (ABIERTO) | Open/released | HIGH | **NOT_TRIGGERED** | Eje Y continúa |
| **Z** | LED encendido (metal) | Metal detected | LOW | **TRIGGERED** ✓ | Eje Z se detiene |

### How the Comparison Works (Internally)

In Marlin's endstop code (simplified):

```cpp
// From Marlin/src/module/endstops.cpp
#define READ_ENDSTOP(P) (digitalRead(P))  // Read pin state

// In the check function:
bool is_triggered = (READ_ENDSTOP(endswitch->pin) == endswitch->hit_state);
```

With our configuration:
- `endswitch->hit_state = LOW` (set in Configuration.h)
- For X closed: `digitalRead(X_MIN_PIN) = LOW` 
- `LOW == LOW` → `true` → **TRIGGERED**

For Y open:
- `digitalRead(Y_MIN_PIN) = HIGH` (pullup active)
- `HIGH == LOW` → `false` → **NOT_TRIGGERED**

For Z with metal:
- `digitalRead(Z_MIN_PIN) = LOW` (sensor activated)
- `LOW == LOW` → `true` → **TRIGGERED**

### Why NOT Use the Old `INVERTING` Defines?

This version of Marlin (bugfix-2.1.x) has deprecated the old `ENDSTOP_INVERTING` defines in favor of the simpler `HIT_STATE` system.

**Old way (removed/compatible)**:
```cpp
#define X_MIN_ENDSTOP_INVERTING true  // Old way, now obsolete
#define X_MIN_ENDSTOP_HIT_STATE HIGH  // Had to set both together
```

**New way (current)**:
```cpp
#define X_MIN_ENDSTOP_HIT_STATE LOW   // Just one define, simpler!
```

The new system is:
- ✅ Simpler (one define instead of two interdependent ones)
- ✅ Less error-prone
- ✅ Works with `ENDSTOPPULLUPS`
- ✅ Compatible with this Marlin version

### Wiring Confirmation for NC Switches with Pullups

If you're unsure about your switch wiring:

**NC (Normally Closed) with Internal Pullups:**
```
Switch:   ---| |---
          NC  COM
Mega Pin: ---[10k pullup]--- VCC
          
State Open (default): Pin reads HIGH (pullup active)
State Closed (pressed): Pin reads LOW (switch connects to GND)
```

**Your Configuration Matches:** `HIT_STATE LOW` correctly reads:
- Closed → LOW → TRIGGERED ✓
- Open → HIGH → NOT_TRIGGERED ✓

### Verification Commands

#### `M119` - Check Current States
```bash
# Send via serial monitor at 115200 baud
M119
```

**Expected Output Structure** (with our config):
```
x_min: TRIGGERED/ NOT_TRIGGERED
y_min: TRIGGERED/ NOT_TRIGGERED
z_min: TRIGGERED/ NOT_TRIGGERED
```

**For Your Setup Expected:**
```
x_min: TRIGGERED    (switch X cerrado)
y_min: NOT_TRIGGERED (switch Y abierto/al medio)
z_min: TRIGGERED    (LED sensor encendido = metal detectado)
```

### Troubleshooting Endstops

| Symptom | Likely Cause | Fix |
|---------|-------------|-----|
| All show `NOT_TRIGGERED` | `HIT_STATE` wrong value | Change to `LOW` (current config) |
| X shows `TRIGGERED` but shouldn't | Switch actually closed | Verify physical switch state |
| X never shows `TRIGGERED` | Switch not closing properly | Check switch mechanics/wiring |
| Z never `TRIGGERED` | Metal not near sensor | Bring metal near Z sensor |
| Z `TRIGGERED` when shouldn't be | Sensor sensitive | Adjust sensor sensitivity or distance |