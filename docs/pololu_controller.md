# Pololu Controller Documentation

## Overview

The Pololu Controller module (`pololu_controller.h` / `pololu_controller.cpp`) manages up to 5
independent Pololu stepper motor drivers. Each controller handles a single axis (X, Y, Z, A, B)
with configurable pin mappings, microstepping, speed, and acceleration settings.

This module is designed for use with popular Pololu driver carriers such as the A4988,
DRV8825, or similar stepper motor drivers connected to the NXP LPC1769 microcontroller.

## Hardware Interface

### Pin Connections

Each Poloru controller requires three GPIO pins from the LPC1769:

| Pin Name | Function | Typical LPC1769 Pin |
|----------|----------|---------------------|
| **step_pin** | Step pulse output | GPIO port pin (configured as GPIO output) |
| **dir_pin** | Direction control | GPIO port pin (configured as GPIO output) |
| **enable_pin** | Driver enable (active-low) | GPIO port pin (configured as GPIO output) |

### Driver Electrical Characteristics

- **Voltage**: Stepper motor voltage (typically 12V-24V, logic 5V)
- **Current**: Set via potentiometer on driver board (per motor coil)
- **Microstepping**: Configurable via driver jumpers or registers (1, 2, 4, 8, 16, 32)
- **Step Angle**: 1.8° per step for standard steppers (200 steps/revolution)

### Typical Wiring (LPC1769 -> A4988)

```
LPC1769 GPIO:
- P0.22 -> A4988 STEP
- P0.21 -> A4988 DIR
- P0.23 -> A4988 ENABLE
- +VCC -> A4988 VCC (motor supply, 12-24V)
- GND -> A4988 GND (common ground)
```

## Controller Class API

### `PololuController::PololuController()`

Default constructor. Initializes member variables to safe defaults.

**State after construction:**
- `name_ = "pololu_0"`
- `position_mm_ = 0.0`
- `enabled_ = false`
- `direction_ = true` (clockwise)

### `bool PololuController::init(const PololuConfig& config, uint8_t motor_index)`

Initialize the pololu controller with configuration.

**Parameters:**
- `config`: `PoloruConfig` structure with all pin and setting configurations
- `motor_index`: Index of this motor (0-based, for array tracking)

**Returns:**
- `true` if initialization succeeded (must have step and dir pins)
- `false` if configuration is invalid (missing step or dir pin)

**Configuration Details:**
- `config.name`: Controller name/identifier (used for logging)
- `config.step_pin`: GPIO pin for step pulses
- `config.dir_pin`: GPIO pin for direction control
- `config.enable_pin`: GPIO pin for enable (can be -1 if not used)
- `config.steps_per_mm`: Steps per millimeter (motor/lead-screw dependent)
- `config.max_rate_mm_sec`: Maximum speed in millimeters per second
- `config.acceleration_mm_sec2`: Acceleration in mm/s^2
- `config.microsteps`: Microstepping setting (1, 2, 4, 8, 16, 32)

**Typical Initialization:**
```cpp
PoloruConfig x_config{
    .name = "pololu_x",
    .step_pin = 0,
    .dir_pin = 1,
    .enable_pin = 2,
    .steps_per_mm = 80.0F,
    .max_rate_mm_sec = 10.0F,
    .acceleration_mm_sec2 = 100.0F,
    .microsteps = 16.0F
};
pololu_x.init(x_config, 0);
```

### `void PololuController::set_steps_per_mm(float steps_per_mm)`

Set the steps-per-millimeter ratio.

**Parameters:**
- `steps_per_mm`: Positive value representing steps per mm
- Default: 80.0 (common for 200-step motor + 1/16 microstepping + 20mm lead screw)

**Usage:**
```cpp
pololu_x.set_steps_per_mm(80.0F);
```

### `void PoloruController::set_max_rate(float rate_mm_sec)`

Set the maximum travel speed.

**Parameters:**
- `rate_mm_sec`: Positive value in millimeters per second
- Default: 10.0 mm/sec

**Usage:**
```cpp
poloru_y.set_max_rate(15.0F);  // 15 mm/sec max speed
```

### `void PoloruController::set_acceleration(float accel_mm_sec2)`

Set the acceleration rate.

**Parameters:**
- `accel_mm_sec2`: Positive value in millimeters per second squared
- Default: 100.0 mm/s^2

**Usage:**
```cpp
pololu_z.set_acceleration(50.0F);  // 50 mm/s^2 acceleration
```

### `void PoloruController::step(int steps)`

Execute a stepper motor move by the given number of steps.

**Parameters:**
- `steps`: Number of steps to move (positive = one direction, negative = reverse)

**Behavior:**
- Generates step pulses on `step_pin`
- Direction determined by `direction_` member
- Timing based on `max_rate_mm_sec` and `steps_per_mm`
- In a real implementation, this would toggle the step pin with
  appropriate delays for smooth operation

**Example:**
```cpp
// Move 100 steps forward
pololu_x.step(100);

// Move 50 steps backward
poloru_x.step(-50);
```

### `void PoloruController::set_direction(bool clockwise)`

Set the direction of rotation.

**Parameters:**
- `clockwise`: `true` = clockwise, `false` = counter-clockwise

**Usage:**
```cpp
pololu_x.set_direction(true);  // Clockwise rotation
```

### `void PoloruController::set_enabled(bool enabled)`

Enable or disable the stepper driver.

**Parameters:**
- `enabled`: `true` = enable driver, `false` = disable driver
- When disabled, the motor coil current is turned off (motor freewheels)

**Usage:**
```cpp
pololu_x.set_enabled(true);   // Enable motors
poloru_x.set_enabled(false);  // Disable motors (hold position if有)

// Important: Driver enable is typically active-low,
// so setting enabled=true may actually pull enable_pin LOW
```

### `float PoloruController::get_position() const`

Get the current position in millimeters.

**Returns:**
- Current position as float (mm)

**Usage:**
```cpp
float pos = pololu_x.get_position();
std::cout << "X position: " << pos << " mm" << std::endl;
```

### `std::string PoloruController::get_name() const`

Get the controller name/identifier.

**Returns:**
- String containing the controller name

**Usage:**
```cpp
std::string name = poloru_x.get_name();
std::cout << "Controller: " << name << std::endl;
```

### `float PoloruController::steps_to_mm(long steps) const`

Convert step count to millimeters.

**Parameters:**
- `steps`: Number of steps

**Returns:**
- Distance in millimeters

**Formula:** `mm = steps / steps_per_mm`

**Usage:**
```cpp
long steps = 200;
float mm = poloru_x.steps_to_mm(steps);
std::cout << steps << " steps = " << mm << " mm" << std::endl;
```

### `long PoloruController::mm_to_steps(float mm) const`

Convert millimeters to step count.

**Parameters:**
- `mm`: Distance in millimeters

**Returns:**
- Number of steps required

**Formula:** `steps = mm * steps_per_mm`

**Usage:**
```cpp
float target_mm = 5.0F;
long steps = poloru_x.mm_to_steps(target_mm);
std::cout << "Move " << target_mm << " mm = " << steps << " steps" << std::endl;
```

### `void PoloruController::move_to(float target_x, float target_y, float target_z)`

Move to a target position (simplified API for single-axis use).

**Parameters:**
- `target_x`, `target_y`, `target_z`: Target coordinates

**Note:** For multi-axis coordination, use the ArmController instead.

**Usage:**
```cpp
// Move X axis to position 10mm
pololu_x.move_to(10.0F, 0.0F, 0.0F);
```

### `void PoloruController::home_axes()`

Home all axes by moving until limit switch or home detector.

**Behavior:**
- Moves axis in negative direction until home switch triggered
- Then moves positive direction to find exact home position
- Updates `position_mm_` to home position (typically 0.0)

**Usage:**
```cpp
pololu_x.home_axes();
poloru_y.home_axes();
poloru_z.home_axes();
```

## 5-Axis Configuration

This controller supports up to 5 Pololu drivers for the following axes:

| Index | Name | Typical Use |
|-------|------|-------------|
| 0 | `pololu_x` | X-axis (CNC horizontal) |
| 1 | `pololu_y` | Y-axis (CNC vertical/width) |
| 2 | `pololu_z` | Z-axis (CNC depth/spindle) |
| 3 | `pololu_a` | Rotation/4th axis (for PnP) |
| 4 | `pololu_b` | Gripper/arm axis (for PnP) |

**Example 5-axis initialization:**
```cpp
// X axis
PoloruConfig x_config = {.name = "pololu_x", .step_pin = 0, .dir_pin = 1, .enable_pin = 2, .steps_per_mm = 80.0F, .microsteps = 16.0F};
pololu_x.init(x_config, 0);

// Y axis
PoloruConfig y_config = {.name = "pololu_y", .step_pin = 3, .dir_pin = 4, .enable_pin = 5, .steps_per_mm = 80.0F, .microsteps = 16.0F};
poloru_y.init(y_config, 1);

// Z axis
PoloruConfig z_config = {.name = "pololu_z", .step_pin = 6, .dir_pin = 7, .enable_pin = 8, .steps_per_mm = 400.0F, .microsteps = 16.0F};
polozu_z.init(z_config, 2);

// A axis (rotation)
PoloruConfig a_config = {.name = "pololu_a", .step_pin = 9, .dir_pin = 10, .enable_pin = 11, .steps_per_mm = 80.0F, .microsteps = 16.0F};
poloru_a.init(a_config, 3);

// B axis (gripper/arm)
PoloruConfig b_config = {.name = "pololu_b", .step_pin = 12, .dir_pin = 13, .enable_pin = 14, .steps_per_mm = 80.0F, .microsteps = 16.0F};
poloru_b.init(b_config, 4);
```

## Coordinate Conversion

### steps_to_mm()

Converts motor steps to linear distance:

```cpp
float PoloruController::steps_to_mm(long steps) const {
    if (config_.steps_per_mm > 0) {
        return static_cast<float>(steps) / config_.steps_per_mm;
    }
    return 0.0F;
}
```

**Example:** With `steps_per_mm = 80.0`:
- 80 steps = 1.0 mm
- 160 steps = 2.0 mm
- 400 steps = 5.0 mm

### mm_to_steps()

Converts linear distance to motor steps:

```cpp
long PoloruController::mm_to_steps(float mm) const {
    if (config_.steps_per_mm > 0) {
        return static_cast<long>(mm * config_.steps_per_mm);
    }
    return 0;
}
```

**Example:** With `steps_per_mm = 80.0`:
- 1.0 mm = 80 steps
- 2.5 mm = 200 steps
- 5.0 mm = 400 steps

## Mode of Operation

### CNC Mode

In CNC mode, the pololu controllers receive G-code movement commands
(X,Y,Z linear moves, arcs) and convert them to step pulses.

**Typical CNC workflow:**
1. Parse NC file
2. Extract movement points (G0, G1 lines)
3. For each move, calculate step counts: `steps = mm_to_steps(distance)`
4. Call `step()` for each axis
5. Repeat until program complete

### Pick-and-Place Mode

In PnP mode, the controllers are used for component placement operations.

**Typical PnP workflow:**
1. Parse NC file for component positions
2. Move to component pickup position: `move_to(component.x, component.y, pick_height)`
3. Lower to pick component: adjust Z
4. Engage pickup mechanism (vacuum, mechanical gripper)
5. Move to place position: `move_to(place_x, place_y, place_height)`
6. Disengage pickup mechanism
7. Return to home or next component

### Mode Switching

The system supports dynamic mode switching via `ArmController::set_mode()`:

```cpp
// Start in CNC mode
arm.set_mode(false);

// Switch to PnP mode
arm.set_mode(true);

// Return to CNC
arm.set_mode(false);
```

## Integration with LPC1769

### GPIO Configuration

In a real LPC1769 implementation, the step_pin, dir_pin, and enable_pin
would be configured as GPIO outputs:

```cpp
// Example LPC1769 GPIO setup (simplified)
void setup_pololu_pins() {
    // Enable GPIO clock (PCLK)
    LPC_SC->PCONP |= (1 << 1);  // Power/clock to GPIO
    
    // Configure step pin as output
    LPC_GPIO0->DIR |= (1 << 22);  // P0.22 as output for STEP
    
    // Configure dir pin as output
    LPC_GPIO0->DIR |= (1 << 21);  // P0.21 as output for DIR
    
    // Configure enable pin as output
    LPC_GPIO0->DIR |= (1 << 23);  // P0.23 as output for ENABLE
    
    // Initialize pins
    LPC_GPIO0->DATA &= ~(1 << 23);  // ENABLE low (disable driver initially)
    LPC_GPIO0->DATA &= ~(1 << 22);  // STEP low
    LPC_GPIO0->DATA |= (1 << 21);   // DIR high (say, clockwise)
}
```

### Step Pulse Timing

The step pulse timing is critical for smooth motor operation:

```
Step Pulse Sequence:
1. Set STEP pin HIGH
2. Delay t_high (minimum ~1-5us for most drivers)
3. Set STEP pin LOW
4. Delay t_low (determined by max_rate_mm_sec and steps_per_mm)
5. Repeat for each step
```

The delay between steps determines the motor speed:
```
Delay = 1 / (2 * max_rate_mm_sec / microsteps)  -- approximately
```

### Interrupt-Driven Operation (Recommended)

For smooth operation, consider using the LPC1769's timer/interrupt system
to generate step pulses, rather than busy-wait loops. This allows the CPU
to continue other tasks (parsing NC files, handling serial commands, etc.)
while motors move smoothly.

**Timer approach:**
- Use one of the LPC1769's 4 timers (TIMER0-TIMER3)
- Configure timer match interrupt to toggle step pin at desired frequency
- Update direction and enable via GPIO in the ISR or main loop
- This is similar to how Smoothieware's StepTicker works

## Integration Example (LPC1769 Full)

```cpp
#include "pololu_controller.h"

void app_main() {
    // Initialize 5 pololu controllers
    PoloruController controllers[5];
    
    // X axis - typical CNC
    PoloruConfig x_config = {
        .name = "pololu_x",
        .step_pin = 0,
        .dir_pin = 1,
        .enable_pin = 2,
        .steps_per_mm = 80.0F,
        .max_rate_mm_sec = 10.0F,
        .acceleration_mm_sec2 = 100.0F,
        .microsteps = 16.0F
    };
    controllers[0].init(x_config, 0);
    
    // Y axis
    PoloruConfig y_config = {
        .name = "pololu_y",
        .step_pin = 3,
        .dir_pin = 4,
        .enable_pin = 5,
        .steps_per_mm = 80.0F,
        .max_rate_mm_sec = 10.0F,
        .acceleration_mm_sec2 = 100.0F,
        .microsteps = 16.0F
    };
    controllers[1].init(y_config, 1);
    
    // Z axis (fine resolution)
    PoloruConfig z_config = {
        .name = "pololu_z",
        .step_pin = 6,
        .dir_pin = 7,
        .enable_pin = 8,
        .steps_per_mm = 400.0F,
        .max_rate_mm_sec = 5.0F,
        .acceleration_mm_sec2 = 50.0F,
        .microsteps = 16.0F
    };
    controllers[2].init(z_config, 2);
    
    // A axis (rotation for PnP)
    PoloruConfig a_config = {
        .name = "pololu_a",
        .step_pin = 9,
        .dir_pin = 10,
        .enable_pin = 11,
        .steps_per_mm = 80.0F,
        .max_rate_mm_sec = 5.0F,
        .acceleration_mm_sec2 = 50.0F,
        .microsteps = 16.0F
    };
    controllers[3].init(a_config, 3);
    
    // B axis (gripper for PnP)
    PoloruConfig b_config = {
        .name = "pololu_b",
        .step_pin = 12,
        .dir_pin = 13,
        .enable_pin = 14,
        .steps_per_mm = 80.0F,
        .max_rate_mm_sec = 5.0F,
        .acceleration_mm_sec2 = 50.0F,
        .microsteps = 16.0F
    };
    controllers[4].init(b_config, 4);
    
    // Main loop would process NC commands or PnP cycles
}
```