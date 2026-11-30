# OEM Kuttercraft CNC - Testing Scripts

## Available Test Scripts

### Script Location
**File**: `/mnt/disk/src/desktop_src/CNC_Firmware/tool_tmp/test_marlin.py`

### Script Purpose
Interactive tool to test Marlin firmware commands for OEM Kuttercraft CNC.
Connects to Arduino Mega 2560 via serial port and sends configuration-specific commands.

## Script Features

### 1. Automatic Port Detection
- Scans for `/dev/ttyACM0`, `/dev/ttyUSB0`, `/dev/ttyS0`
- Tests each port with `M119` command
- Confirms Arduino presence before proceeding

### 2. Menu-Driven Interface
```
MARLIN FIRMWARE TEST - OEM Kuttercraft CNC

Opciones:
1. M119 - Ver estados de fines de carrera
2. G28 - Homming automático (todos ejes)
3. G28 Z solo - Homming eje Z
4. G28 X Y - Homming ejes X e Y
5. Salir
```

### 3. Command: M119 (Endstop States)
**What it does**: Reports current state of all endstops  
**Expected with current configuration**:

| Eje | Configuración | Esperado cuándo |
|-----|-------------|----------------|
| X | Switch NC cerrado | `TRIGGERED` (cuando switch está cerrado) |
| Y | Switch al medio (abierto) | `NOT_TRIGGERED` (cuando switch está abierto) |
| Z | LED sensor encendido (metal) | `TRIGGERED` (cuando hay metal detectado) |

**What the script does**:
- Sends `M119` to Arduino
- Receives and displays the response
- Attempts to identify `TRIGGERED` or `NOT_TRIGGERED` states
- Shows which axes are mentioned in the response

### 4. Command: G28 (Homing)
**What it does**: Homming automático de todos los ejes  
**Expected behavior with current configuration**:

| Eje | Movement | Stop Condition |
|-----|----------|----------------|
| X | Moves toward X_MIN switch | Stops when switch NC cerrado (TRIGGERED) |
| Y | Moves toward Y_MIN switch | Stops when switch state appropriate |
| Z | Moves toward Z sensor | Stops cuando LED encendido (metal detectado) - USE_PROBE_FOR_Z_HOMING |

**What the script does**:
- Sends `G28` to Arduino
- Waits 20 seconds for homming to complete
- Attempts to read any response after homming
- Instructs user to observe physical axis movement

### 5. Command: G28 Z Solo
**What it does**: Homming solo del eje Z  
**Expected**: Z axis moves toward proximity sensor until metal detected  
**Wait time**: ~15 seconds

### 6. Command: G28 X Y Solo
**What it does**: Homming solo de ejes X e Y  
**Expected**: X e Y se mueven a sus switches NC  
**Wait time**: ~15 seconds

## How to Use the Script

### Prerequisites
1. Arduino Mega 2560 with Marlin firmware uploaded
2. Serial connection at 115200 baud
3. Arduino port identified (usually `/dev/ttyACM0`)

### Execution
```bash
cd /mnt/disk/src/desktop_src/CNC_Firmware
python3 tool_tmp/test_marlin.py
```

### Step-by-Step Usage

#### 1. Launch Script
```bash
python3 tool_tmp/test_marlin.py
```
- Script detects Arduino port
- Shows main menu
- Connects to identified port

#### 2. Select Option 1: M119
- Sends `M119` to check endstop states
- Displays raw response (has some noise from LCD)
- Identifies and shows detected states
- Shows summary: how many axes found as TRIGGERED/NOT_TRIGGERED

#### 3. Select Option 2: G28 (Recommended First)
- Sends `G28` for homming all axes
- Instructs to wait 20 seconds
- After waiting, checks for any serial response
- **Physical observation is key**: Watch the axes move!
- X/Y move to switches, Z moves toward sensor

#### 4. Select Option 3 or 4
- Homming specific axes
- Same physical observation approach

#### 5. Exit
- Select option 5 or press Ctrl+C
- Script closes serial connection
- Exits gracefully

### Interpreting Results

#### M119 Results Interpretation
```
✅ Detectado: TRIGGERED en respuesta
! Detectado: NOT_TRIGGERED en respuesta
✓ Detectado: Mención a fines de carrera X/Y/Z
```

**Good Signs**:
- X shows TRIGGERED when switch closed
- Y shows NOT_TRIGGERED when open
- Z shows TRIGGERED when LED encendido (metal)

**Concerning Signs**:
- All show NOT_TRIGGERED
- Unexpected combinations
- No axis mentions in response

#### G28 Results Interpretation
**Physical observation is more important than serial output**:

**Successful Homming Signs**:
- X axis moves left/right and stops when switch closed
- Y axis moves forward/backward and stops at appropriate position
- Z axis moves down/toward sensor and stops when LED encendido
- All axes stop moving without crashing

**Concerning Signs**:
- Axes crash into endpoints
- No movement at all
- Motors make concerning noises
- Axes move away from expected endpoints

### Script Technical Details

#### Port Detection Logic
```python
# Scans /dev/ttyACM* /dev/ttyUSB*
# Tests each with M119
# Returns first port that responds with endstop-related data

# Falls back to common ports:
# - /dev/ttyACM0
# - /dev/ttyUSB0  
# - /dev/ttyS0
# - /dev/ttyTHS1 (for some Linux setups)
```

#### M119 Response Handling
```python
# Sends M119 + newline
# Waits 1.5 seconds
# Reads available data for 3 seconds total
# Decodes with utf-8 error replacement (handles LCD noise)
# Returns full text response
```

#### State Detection Heuristics
- Searches for patterns like `X_MIN: TRIGGERED`, `Y_MIN NOT_TRIGGERED`, etc.
- If patterns not found, uses axis mention detection
- Falls back to configuration-based expected states
- Always reports what it finds, even if "UNKNOWN"

### Script Customization

#### Changing the Port
If your Arduino is on a different port, modify:
```python
ports = ['/dev/ttyACM0', '/dev/ttyUSB0', '/dev/ttyS0']
```

#### Changing the Baud Rate
```python
ser = serial.Serial(port, 9600, timeout=5)  # Default 115200
```

#### Adding New Commands
To add new commands, edit the main `while` loop and add:
```python
elif choice == 'N':
    # New command logic
    response = send_command(ser, 'YOUR_COMMAND')
    # Display results
```

### Known Issues and Workarounds

#### LCD Noise
- The RepRapDiscount Full Graphic display sends data that interferes with serial
- **Workaround**: The script reads available data and tries to filter useful info
- **Alternative**: Use hardware serial terminal (Putty, TeraTerm) for cleaner output

#### No Response After G28
- **Normal**: During homming, Marlin controls motors, doesn't respond serial
- **Workaround**: Wait 20+ seconds, then send `M119` to check endstop states
- **Physical verification**: Watch the axes move (more reliable than serial)

#### Corrupted Text
- LCD data mixed with endstop responses
- **Workaround**: Look for keywords like `TRIGGERED`, `NOT_TRIGGERED`, `X_MIN`, etc.
- **Alternative**: Use shorter commands or reset Arduino between tests

### Future Enhancements

#### Planned Features
- [ ] Cleaner LCD noise filtering
- [ ] Graphical output (progress bars, status indicators)
- [ ] Save/load test results
- [ ] Additional commands (G29 bed leveling, M104/M105 temperature)
- [ ] Automatic calibration routines
- [ ] Export results to JSON/CSV

#### Possible Additions
- Temperature testing (M104, M105, M105)
- Stepper current testing
- Endstop continuity testing with multimeter
- Z probe repeatability tests

### Security and Safety

#### Safety Warnings
1. **Always observe axes during G28**: Never leave unattended during homming
2. **Check endstop functionality**: Ensure switches/sensors actually stop motion
3. **Keep hands clear**: Moving axes can pinch or hurt
4. **Unplug if needed**: If axes behave unexpectedly, cut power immediately

#### Script Limitations
- No physical safety interlocks
- Assumes firmware is correctly configured
- May not work with radically different Marlin configurations
- Test in safe environment before critical use

### Dependencies

#### Required
- Python 3.x
- `pyserial` library: `pip install pyserial`
- Arduino Mega 2560 with Marlin firmware
- Serial port access (may need `chmod` or group membership)

#### Tested On
- Linux (Ubuntu/Debian arm64/x86)
- Arduino Mega 2560 + RAMPS 1.4
- Marlin bugfix-2.1.x firmware
- RepRapDiscount Full Graphic Smart Controller

### Troubleshooting Script Issues

| Problem | Likely Cause | Fix |
|---------|-------------|-----|
| "No Arduino found" | Wrong port or Arduino not powered | Check connections, try different port |
| "Error reading input" | Terminal/interrupt issue | Press Ctrl+C to exit, restart script |
| M119 shows nothing | Serial noise from LCD | Try again, or use hardware terminal |
| G28 doesn't move axes | Firmware issue or wrong config | Verify Configuration.h changes |
| Too much LCD noise | Display sending data | Use hardware terminal instead |
| Script exits unexpectedly | KeyboardInterrupt | Run with `python3 script.py` normally |

### History
- **Created**: During OEM Kuttercraft CNC firmware configuration session
- **Purpose**: Help users verify and test Marlin configuration
- **Updated**: Multiple times during configuration process
- **Tested**: With configured firmware for Kuttercraft CNC setup

### Related Documentation
- `PROJECT_SUMMARY.md` - Overall project overview
- `CONFIGURATION_CHANGES.md` - All Configuration.h changes documented
- `ENDSTOP_CONFIGURATION.md` - Detailed endstop logic and theory
- `Z_AXIS_DIRECTION.md` - Z axis direction problem and fix
- `README.md` (if exists) - Project-specific additional docs