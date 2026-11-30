# NC File Parser Documentation

## Overview

The NC Parser (`nc_parser.h` / `nc_parser.cpp`) is responsible for reading and interpreting
NC (Numerical Control) and G-code files. It extracts movement paths, component positions,
and other relevant data for both CNC machining and pick-and-place operations.

## File Format Support

### Supported G-Codes

| G-Code | Description | Parser Handling |
|--------|-------------|-----------------|
| **G21** | Set metric units | Sets `metric = true` |
| **G20** | Set inch units | Sets `metric = false` |
| **G0** | Rapid positioning | Classified as `LINEAR` move |
| **G1** | Linear interpolation | Classified as `LINEAR` move |
| **G2** | Clockwise arc | Classified as `ARC` move |
| **G3** | Counterclockwise arc | Classified as `ARC` move |
| **G4** | Dwell | Classified as `DWELL` move |
| **G10** | WCS offset setting | Classified as `PLACEMENT` |
| **G28** | Home position | Classified as `LINEAR` move |
| **G30** | Probe point | Classified as `LINEAR` move |

### NC/G-Code Syntax

Standard NC format supported:

```
G0 X10 Y20 F1000      ; Rapid move to X10 Y20 at 1000 mm/min
G1 X30 Y40 F500       ; Linear move to X30 Y40 at 500 mm/min
G2 X50 Y50 I10 J5     ; Clockwise arc with I,J offsets
G4 P500                 ; Dwell 500 milliseconds
M3 S1000                ; Spindle on at 1000 RPM
```

### Component Placement Commands

The parser identifies component placement lines with these patterns:

- **X,Y coordinates**: Required for placement positioning
- **R followed by designator**: e.g., `R1`, `R2`, `C10` - reference designator
- **T followed by side**: e.g., `T0` (top), `T1` (bottom)
- **S followed by rotation**: e.g., `S45` - rotation in degrees

Example placement line:

```
R1 Top S45 X15 Y20
```

This represents component `R1` on the top side at position X=15, Y=20, rotated 45 degrees.

## Parser Class API

### `NCParser::parse_file(const std::string& content)`

Parses the entire NC file content.

**Parameters:**
- `content`: String containing the full NC file content

**Returns:**
- `true` if file was parsed (has at least one G-code line)
- `false` if file was empty or had no valid G-code lines

### `NCParser::get_data() const`

Returns the parsed NC file data structure.

**Returns:**
- `NCFileData` containing:
  - `gcode_lines`: All parsed G-code lines
  - `components`: Detected component placements
  - `moves`: Extracted movement coordinate points
  - `metric`: Whether file uses metric units (G21/G20)
  - `feed_rate_multiplier`: Default feed rate factor

### `NCParser::get_components() const`

Returns the vector of detected component placements.

**Returns:**
- `std::vector<NCComponent>` - each with reference, position, side, rotation

### `NCParser::get_moves() const`

Returns the vector of movement coordinate points.

**Returns:**
- `std::vector<NCPoint>` - each with x, y, z, e, feed_rate

### `NCParser::is_metric() const`

Checks if the NC file uses metric units.

**Returns:**
- `true` if G21 was encountered, `false` if G20

### `NCParser::get_feed_rate() const`

Gets the default feed rate multiplier.

**Returns:**
- `float` - default feed rate multiplier (1000.0 for mm/min conversion)

## Coordinate Extraction

The parser extracts X, Y, Z, E parameters from G-code lines using the `extract_coords()` method.

**Extraction Pattern:**
- Looks for letter-addressed parameters: X, Y, Z, E
- Format: `Letter value` (e.g., `X10.5`, `Y-5.2`, `Z0.3`)
- Missing parameters default to 0.0

**Example:**
```
Input:  "G1 X15.5 Y25.0 F1000"
Output: x=15.5, y=25.0, z=0.0, e=0.0, feed_rate derived from F parameter
```

## Component Position Extraction

The `is_placement_command()` method identifies component placement lines by:

1. **Checking for X and Y coordinates** - required for any placement
2. **Extracting reference designator** - `R1`, `R2`, `C1`, etc.
3. **Extracting side** - `T0` (top) or `T1` (bottom)
4. **Extracting rotation** - `S45` for 45 degrees, or `R45`

**Valid placement patterns:**

```
R1 X10 Y20        ; Component R1 at X10,Y20
R2 Top S30 X30 Y30 ; Component R2, top side, 30deg rotation
C10 Bottom S90 X40 Y40 ; Component C10, bottom side, 90deg rotation
```

## Classification

`NCParser::classify_gcode()` classifies each line into one of these types:

- `NONE`: Not a recognized G-code
- `LINEAR`: G0 or G1 linear move
- `ARC`: G2 or G3 circular move
- `DWELL`: G4 dwell command
- `PLACEMENT`: G10 or component placement commands
- `ENDFILE`: G30 or program end markers

## Usage Example

```cpp
#include "nc_parser.h"
#include <iostream>

int main() {
    // Read NC file
    std::ifstream file("design.nc");
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    
    // Parse
    CNC::NCParser parser;
    parser.parse_file(content);
    
    // Analyze
    const auto& data = parser.get_data();
    std::cout << "Lines: " << data.gcode_lines.size() << std::endl;
    std::cout << "Components: " << data.components.size() << std::endl;
    std::cout << "Metric: " << (data.metric ? "yes" : "no") << std::endl;
    
    // Extract components for pick-and-place
    for (const auto& comp : data.components) {
        std::cout << "Component " << comp.reference
                  << " at X=" << comp.position.x
                  << " Y=" << comp.position.y
                  << " Side=" << comp.side << std::endl;
    }
    
    return 0;
}
```