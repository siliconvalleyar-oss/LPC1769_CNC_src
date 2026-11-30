# Arm Controller (Pick-and-Place) Documentation

## Overview

The Arm Controller module (`arm_controller.h` / `arm_controller.cpp`) provides pick-and-place
capabilities for the LPC1769 CNC firmware. The controller is designed to be **convertible**
between CNC mode and Pick-and-Place (PnP) mode, allowing the same hardware to function
as either a CNC machine or a component placement machine for PCB assembly.

## Class API

### `ArmController::ArmController()`

Default constructor. Initializes arm to CNC mode with zero position.

**State after construction:**
- `pnp_mode_ = false` (CNC mode by default)
- `current_x_ = 0.0`, `current_y_ = 0.0`, `current_z_ = 0.0`
- `x_controller_ = y_controller_ = z_controller_ = nullptr`
- `config_` uses default PickPlaceSettings

### `bool ArmController::init(const PickPlaceConfig& config)`

Initialize the arm controller with pick-and-place configuration.

**Parameters:**
- `config`: `PickPlaceConfig` structure with all PnP settings

**Configuration Fields:**
| Field | Type | Default | Description |
|-------|------|---------|-------------|
| `home_position` | `std::string` | `"0:0:0"` | Home coordinates X:Y:Z |
| `pick_position` | `std::string` | `"0:0:10"` | Pick-up position |
| `place_position` | `std::string` | `"10:10:10"` | Place position |
| `component_clearance` | `float` | `5.0F` | Clearance height above components (mm) |
| `pick_height` | `float` | `10.0F` | Height for picking up component (mm) |
| `place_height` | `float` | `10.0F` | Height for placing component (mm) |
| `convertible_to_cnc` | `bool` | `true` | Can switch between CNC and PnP |

**Returns:**
- `true` if initialization succeeded
- `false` if configuration is invalid

**Usage:**
```cpp
PickPlaceConfig pnp_config{
    .home_position = "0:0:0",
    .pick_position = "0:0:10",
    .place_position = "10:10:10",
    .component_clearance = 5.0F,
    .pick_height = 10.0F,
    .place_height = 10.0F,
    .convertible_to_cnc = true
};
arm.init(pnp_config);
```

### `void ArmController::set_mode(bool pnp_mode)`

Switch between CNC mode and Pick-and-Place mode.

**Parameters:**
- `pnp_mode`: `true` = PnP mode, `false` = CNC mode

**Behavior:**
- When switching to PnP mode: Adjusts movement semantics for component placement
- When switching to CNC mode: Resumes normal CNC movement interpretation
- Mode state is tracked in `pnp_` member variable

**Usage:**
```cpp
// Start in CNC mode
arm.set_mode(false);

// Switch to pick-and-place mode for component placement
arm.set_mode(true);

// Return to CNC mode
arm.set_mode(false);
```

**Example mode switch workflow:**
```cpp
// CNC mode: continuous toolpath moves
arm.set_mode(false);
arm.move_to_component(component_position);

// PnP mode: discrete component placement
arm.set_mode(true);
arm.move_to_component(component_position);
arm.pick_component();
arm.place_component();
```

### `bool ArmController::is_pnp_mode() const`

Check if the arm is currently in Pick-and-Place mode.

**Returns:**
- `true` if in PnP mode
- `false` if in CNC mode

**Usage:**
```cpp
if (arm.is_pnp_mode()) {
    std::cout << "Currently in PnP mode" << std::endl;
} else {
    std::cout << "Currently in CNC mode" << std::endl;
}
```

### `bool ArmController::move_to_component(const NCComponent& component)`

Move the arm to a component position extracted from an NC file.

**Parameters:**
- `component`: `NCComponent` structure with position, side, rotation info

**Behavior (PnP Mode):**
1. Move to component X,Y position
2. Raise to clearance height (`component_clearance`)
3. Move to pick height (`pick_height`)
4. Lower for component pickup
5. Update current position tracking

**Behavior (CNC Mode):**
1. Direct move to component X,Y,Z position
2. Simple position update

**Returns:**
- `true` if move was initiated successfully

**Usage:**
```cpp
NCComponent comp{
    .reference = "R1",
    .position = {15.0F, 25.0F, 0.0F, 0.0F},
    .side = "top",
    .rotation = "0 degrees"
};

arm.move_to_component(comp);
std::cout << "Arm at: " << arm.get_position() << std::endl;
```

### `void ArmController::move_to_home()`

Move the arm to the home position defined in configuration.

**Behavior:**
- If `home_position` is set in config: Parse "X:Y:Z" and move there
- If not set: Move to origin (0, 0, 0)
- Updates all axis current positions to home

**Usage:**
```cpp
arm.move_to_home();
std::cout << "At home: " << arm.get_position() << std::endl;
```

### `void ArmController::pick_component()`

Initiate component pickup sequence.

**Behavior (PnP Mode):**
1. Move Z axis to pick height (`config_.pick_height`)
2. Engage pickup mechanism (vacuum valve, mechanical gripper)
3. In a real implementation: activate the pick hardware

**Behavior (CNC Mode):**
- No-op (CNC mode doesn't have pickup capability)

**Usage:**
```cpp
arm.pick_component();
// ... wait for pickup to complete ...
// Then move to place position
```

### `void ArmController::place_component()`

Initiate component placement sequence.

**Behavior (PnP Mode):**
1. Move Z axis to place height (`config_.place_height`)
2. Disengage pickup mechanism (release vacuum, open gripper)
3. Move to place position with component clearance
4. Update current position

**Behavior (CNC Mode):**
- No-op

**Usage:**
```cpp
arm.place_component();
// Component placed, can now move to next component or home
```

### `void ArmController::cycle_component(const NCComponent& component)`

Execute a complete pick-and-place cycle for one component.

**Sequence:**
1. `move_to_component()` - Move to component position
2. `pick_component()` - Pick up the component
3. `move_to_component()` - Move to place position (offset from original)
4. `place_component()` - Place the component
5. `move_to_home()` - Return to home position

**Usage:**
```cpp
NCComponent comp{
    .reference = "R1",
    .position = {15.0F, 25.0F, 0.0F, 0.0F},
    .side = "top",
    .rotation = "0 degrees"
};

arm.cycle_component(comp);
// Component R1 has been picked from (15,25) and placed elsewhere
```

### `std::string ArmController::get_position() const`

Get current arm position as a formatted string.

**Returns:**
- String formatted as `"X: xx.xx Y: yy.yy Z: zz.zz"`

**Usage:**
```cpp
std::string pos = arm.get_position();
std::cout << "Current position: " << pos << std::endl;
// Output: "Current position: X: 15.00 Y: 25.00 Z: 10.00"
```

### `void ArmController::set_pololu_controllers(PololuController* x, PoloruController* y, PoloruController* z)`

Assign pololu controllers to the arm's X, Y, Z axes.

**Parameters:**
- `x`: Pointer to X-axis PoloruController
- `y`: Pointer to Y-axis PoloruController
- `z`: Pointer to Z-axis PoloruController

**Usage:**
```cpp
PoloruController x_ctrl, y_ctrl, z_ctrl;
// ... initialize controllers ...
arm.set_pololu_controllers(&x_ctrl, &y_ctrl, &z_ctrl);
```

## Mode Conversion Workflow

The arm controller's key feature is convertibility between CNC and PnP modes:

### CNC Mode (`arm.set_mode(false)`)

- Movement commands are continuous toolpath moves
- `move_to_component()` behaves as a direct CNC move
- Suitable for: milling, drilling, engraving operations
- No component pickup/place logic

### Pick-and-Place Mode (`arm.set_mode(true)`)

- Movement commands are discrete component placement operations
- `move_to_component()` navigates to component positions
- `pick_component()` engages pickup mechanism
- `place_component()` deposits component at target location
- Suitable for: PCB assembly, component placement

**Complete Convertibility Example:**

```cpp
#include "nc_parser.h"
#include "arm_controller.h"
#include "pololu_controller.h"
#include <iostream>

int main() {
    // Initialize 3 pololu controllers for X, Y, Z
    PoloruController x_ctrl, y_ctrl, z_ctrl;
    
    PoloruConfig x_config{.name = "pololu_x", .step_pin = 0, .dir_pin = 1, .enable_pin = 2,
                          .steps_per_mm = 80.0F, .microsteps = 16.0F};
    x_ctrl.init(x_config, 0);
    
    // ... initialize y_ctrl, z_ctrl similarly ...
    
    // Initialize arm with pololu controllers
    ArmController arm;
    arm.set_pololu_controllers(&x_ctrl, &y_ctrl, &z_ctrl);
    
    // Load and parse NC file
    std::ifstream file("design.nc");
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    NCParser parser;
    parser.parse_file(content);
    
    // Mode 1: CNC operation
    arm.set_mode(false);
    std::cout << "=== CNC Mode ===" << std::endl;
    const auto& moves = parser.get_moves();
    for (const auto& move : moves) {
        // Move in CNC mode
        arm.move_to_component({});
    }
    
    // Mode 2: Pick-and-Place operation
    arm.set_mode(true);
    std::cout << "\n=== PnP Mode ===" << std::endl;
    const auto& components = parser.get_components();
    for (const auto& comp : components) {
        arm.move_to_component(comp);
        arm.pick_component();
        arm.place_component();
    }
    
    // Return to home
    arm.move_to_home();
    
    std::cout << "\nFinal position: " << arm.get_position() << std::endl;
    std::cout << "Mode: " << (arm.is_pnp_mode() ? "PnP" : "CNC") << std::endl;
    
    return 0;
}
```