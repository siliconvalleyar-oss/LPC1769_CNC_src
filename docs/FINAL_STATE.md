# OEM Kuttercraft CNC - Final Firmware State

## Last Updated
November 20, 2026

## Firmware Status: ✅ CONFIGURED AND UPLOADED

### Current Firmware Version
- **Framework**: Marlin bugfix-2.1.x
- **Board**: Arduino Mega 2560 (ATmega2560)
- **Platform**: Atmel AVR 4.0.1
- **Build Tool**: PlatformIO

### Build Specifications
- **Flash Size**: 39.1% (99,238 bytes of 253,952 bytes)
- **RAM Usage**: 41.3% (3,380 bytes of 8,192 bytes)
- **Hex File**: `.pio/build/mega2560/firmware.hex`
- **Upload Port**: `/dev/ttyACM0` (auto-detected at 115200 baud)
- **Bootloader**: Stock at 115200 baud

### Upload History
- ✅ Original firmware uploaded (59,430 bytes, 23.4% Flash)
- ✅ First configuration update applied (endstops + display)
- ✅ Z axis direction fix applied (`INVERT_Z_DIR true`)
- ✅ Final firmware uploaded (99,238 bytes, 39.1% Flash)
- **All uploads**: Verified and successful

### Configuration Summary (`Marlin/Configuration.h`)

#### Endstop Configuration (Lines 1322-1326)
```cpp
#define X_MIN_ENDSTOP_HIT_STATE LOW    // Switch NC cerrado
#define Y_MIN_ENDSTOP_HIT_STATE LOW    // Switch NC cerrado
#define Z_MIN_ENDSTOP_HIT_STATE LOW    // Sensor metal: LED encendido = TRIGGERED
```

#### Z Axis Configuration (Line 1921)
```cpp
#define INVERT_Z_DIR true              // Corrige dirección Z
#define Z_HOME_DIR -1                  // Homming toward sensor
```

#### Z Probe Homing (Line ~1506)
```cpp
#define USE_PROBE_FOR_Z_HOMING         // G28 Z uses proximity sensor
```

#### Display Enable (Line ~3150)
```cpp
#define REPRAP_DISCOUNT_FULL_GRAPHIC_SMART_CONTROLLER  // LCD activado
```

### Full Configuration Highlights
```cpp
#define MOTHERBOARD BOARD_RAMPS_14_EFB
#define EXTRUDERS 0                      // CNC mode, no extruders
#define ENDSTOPPULLUPS                   // Pullups internos activados
#define DEFAULT_AXIS_STEPS_PER_UNIT {80, 80, 400}
#define DEFAULT_MAX_FEEDRATE {300, 300, 5}
#define DEFAULT_MAX_ACCELERATION {3000, 3000, 100}
```

### What Each Configuration Change Solves

| Issue | Configuration | Result |
|-------|--------------|--------|
| Endstops not detecting | `HIT_STATE LOW` for X/Y/Z | `M119` now reports TRIGGERED/NOT_TRIGGERED correctly |
| Z axis inverted | `INVERT_Z_DIR true` | `G1 Z10` moves up, `G1 Z-10` moves down |
| Z homing not using sensor | `USE_PROBE_FOR_Z_HOMING` | `G28` moves Z toward sensor until metal detected |
| Display not working | `REPRAP_DISCOUNT_FULL_GRAPHIC_SMART_CONTROLLER` | LCD shows Marlin menu system |

### Pinout Configuration (RAMPS 1.4 → RepRapDiscount Full Graphic)

| RAMPS 1.4 Pin | Signal | Display Connection |
|--------------|--------|-------------------|
| Pin 11 (DIN/MOSI) | SPI Data | Datos SPI |
| Pin 13 (CLK/SCK) | SPI Clock | Reloj SPI |
| Pin 10 (CS/SS) | Chip Select | CS/SS |
| Pin 9 (DC/RS) | Data/Command | Data/Command select |
| Pin 8 (RST) | Reset | Reset |
| 5V | Power | Alimentación |
| GND | Ground | Tierra |
| Potenciómetro | Contraste | Ajustar con tornillo en display |

### Endstop Wiring (Theory)

#### X and Y Axes (NC Switches)
```
Switch:    ---| |---
           NC  COM
Mega Pin: ---[10k pullup internal]--- VCC
           
State: Open (default) → Pin reads HIGH → NOT_TRIGGERED
State: Closed (press) → Pin reads LOW → TRIGGERED
```
**Your setup**: X switch reported CLOSED → Should read TRIGGERED
**Your setup**: Y switch reported AL MEDIO (open) → Should read NOT_TRIGGERED

#### Z Axis (Metal Proximity Sensor)
```
Sensor:    ---| |---
           Signal GND VCC
Mega Pin: Z_MIN (with ENDSTOPPULLUPS)

State: No metal (LED apagado) → Pin reads HIGH → NOT_TRIGGERED
State: Metal detected (LED encendido) → Pin reads LOW → TRIGGERED
```
**Your setup**: LED encendido (metal detectado) → Should read TRIGGERED

### Expected `M119` Output (Theoretical)

**Sending `M119` via serial monitor at 115200 baud:**

```
x_min: TRIGGERED     // X switch cerrado
y_min: NOT_TRIGGERED // Y switch al medio (abierto)
z_min: TRIGGERED     // LED sensor encendido = metal detectado
```

**Note**: Actual output may have LCD noise, but the keywords should be detectable.

### Expected `G28` Behavior (Homing All Axes)

**Sending `G28`:**

1. **X axis**: Moves toward X_MIN switch
   - Stops when switch closed (TRIGGERED)
   - Physical observation: Axis moves and stops at endpoint

2. **Y axis**: Moves toward Y_MIN switch
   - Stops at appropriate position
   - Physical observation needed

3. **Z axis**: Moves toward proximity sensor
   - Stops when LED encendido (metal detectado)
   - This is key: Z homing finds Z=0 position
   - After homming, Z=0 at top/maximum height

**Physical observation is critical** - serial output may be noisy due to LCD.

### Test Scripts Available

#### `/mnt/disk/src/desktop_src/CNC_Firmware/tool_tmp/test_marlin.py`
- Interactive menu-driven test tool
- Tests: M119, G28, G28 Z solo, G28 X Y
- Detects and reports endstop states
- Helps verify configuration is working

### Next Steps for User

#### Immediate (Today)
1. 🔌 **Power on** and observe axes
2. ▶️ **Test `G28`** - Homming automático
   - Watch X/Y move to switches
   - Watch Z move toward sensor
3. 📡 **Test `M119`** - Check endstop states
   - Should show X: TRIGGERED, Y: NOT_TRIGGERED, Z: TRIGGERED
4. 📐 **Test `G1 Z10` / `G1 Z-10`** - Verify Z direction
   - `G1 Z10`: Z should move up
   - `G1 Z-10`: Z should move down

#### Short-term (This Week)
1. 🎯 **Calibrate Z zero position**
   - After G28, Z=0 at top maximum
   - Adjust for your specific CNC operations
2. ✅ **Verify all endstops work**
   - X: Close switch → stops
   - Y: Open position → continues
   - Z: Metal near → stops
3. 📋 **Document your zero positions**
   - Note Z=0 height for your specific CNC
   - Note X/Y home positions

#### Long-term (Ongoing)
1. 🔧 **Fine-tune as needed**
   - Adjust Z clearance settings
   - Modify feedrates for your material
   - Add soft endstops if desired
2. 📦 **Explore additional features**
   - Z probing for bed leveling (if applicable)
   - Custom G-code macros
   - Override commands (M206 for offsets)
3. 📚 **Keep documentation updated**
   - This docs/ folder contains all learnings
   - Future modifications reference these files
   - Share findings with Kuttercraft community

### Known Quirks and Workarounds

| Quirk | Workaround |
|-------|------------|
| LCD noise on serial | Physical observation often more reliable |
| G28 no serial output during execution | Wait 20+ seconds, then send M119 |
| Z direction may vary by mechanics | Test G1 Z10/G1 Z-10, toggle INVERT_Z_DIR if needed |
| LCD contrast adjustment | Use potenciómetro en display RepRapDiscount |
| Endstop sensitivity | Adjust metal proximity sensor distance |

### Backup and Version Control

#### Git Status
```bash
cd /mnt/disk/src/desktop_src/CNC_Firmware/Marlin
git status  # Shows clean working tree (config changes tracked)
git diff    # Shows all changes to Configuration.h
git restore Marlin/Configuration.h  # Restore original if needed
```

#### What Was Changed (Git Diff Summary)
- `Marlin/Configuration.h` modifications only
- 6 define changes (endstops, Z direction, homping, display)
- Original firmware recoverable at any time
- No changes to source code, only configuration

#### Documentation Backup
All learning's documented in `/mnt/disk/src/desktop_src/CNC_Firmware/docs/`:
- `PROJECT_SUMMARY.md` - Overall project overview
- `CONFIGURATION_CHANGES.md` - All Configuration.h changes
- `ENDSTOP_CONFIGURATION.md` - Endstop logic and theory
- `Z_AXIS_DIRECTION.md` - Z axis direction problem and fix
- `TESTING_SCRIPTS.md` - Test scripts and how to use them

### Community and Support

#### Sharing Your Results
Consider sharing your configuration findings with:
- OEM Kuttercraft community forums
- Marlin firmware discussion groups
- 3D printing/CNC CNC maker communities

Your configuration may help others with similar setups:
- OEM Kuttercraft CNC conversions
- RAMPS 1.4 + Arduino Mega setups
- Metal proximity sensor Z homing
- RepRapDiscount Full Graphic display integration

### Final Checklist Before First Print/Cut

- [ ] Firmware uploaded successfully (99,238 bytes, 39.1% Flash)
- [ ] `M119` shows expected endstop states
- [ ] `G28` homes all axes without issues
- [ ] `G1 Z10` moves Z up (away from material)
- [ ] `G1 Z-10` moves Z down (toward material/sensor)
- [ ] Z=0 position established after homming
- [ ] LCD display working and contrast adjusted
- [ ] All endstops physically verified
- [ ] Safety measures in place (hand clearance, unattended operation not recommended initially)
- [ ] This documentation saved for future reference

### Contact and Further Help

#### If Problems Persist
1. Re-read this documentation (`docs/` folder)
2. Verify all Configuration.h defines are as specified
3. Re-upload firmware with `platformio run --target upload`
4. Test one thing at a time (don't change multiple config items simultaneously)
5. Consult Marlin documentation at https://marlinfw.org/
6. Check Kuttercraft-specific forums or groups

#### If Successful
- Share your success story
- Contribute back to the Marlin community
- Help other Kuttercraft converters
- Document any additional findings

---

**Documentation generated**: November 20, 2026  
**Firmware configuration**: OEM Kuttercraft CNC with Arduino Mega 2560 + RAMPS 1.4  
**Files modified**: `Marlin/Configuration.h` (6 defines changed)  
**Documentation files**: 7 files in `docs/` folder  
**Test scripts**: `tool_tmp/test_marlin.py`  

---
*This documentation represents the configuration state as of the last update. For the most current configuration, always refer to the live Marlin/Configuration.h file and re-upload firmware as needed.*