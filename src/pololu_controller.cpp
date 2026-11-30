#include "pololu_controller.h"
#include <cmath>

namespace CNC {

PololuController::PololuController()
    : name_("pololu_0"),
      position_mm_(0.0F),
      enabled_(false),
      direction_(true) {}

PololuController::~PololuController() {}

bool PololuController::init(const PololuConfig& config, uint8_t motor_index) {
    config_ = config;
    name_ = config.name;

    // Validate pins and settings
    if (config_.step_pin == 0 || config_.dir_pin == 0) {
        return false; // Must have step and dir pins
    }

    // Default settings if not specified
    if (config_.steps_per_mm <= 0) {
        // Typical default for pololu with 1.8° motor, 1/16 microstepping,
        // 200 steps/rev, common lead screw or belt: ~80 steps/mm
        config_.steps_per_mm = 80.0F;
    }

    if (config_.max_rate_mm_sec <= 0) {
        config_.max_rate_mm_sec = 10.0F;  // 10 mm/sec default
    }

    if (config_.acceleration_mm_sec2 <= 0) {
        config_.acceleration_mm_sec2 = 100.0F;  // 100 mm/s^2 default
    }

    if (config_.microsteps <= 0) {
        config_.microsteps = 16.0F;  // Default 1/16 microstepping
    }

    position_mm_ = 0.0F;
    enabled_ = false;

    // In a real implementation, this would configure the LPC1769 GPIO
    // for the stepper driver pins. Here we just validate and store.

    return true;
}

void PololuController::set_steps_per_mm(float steps_per_mm) {
    if (steps_per_mm > 0) {
        config_.steps_per_mm = steps_per_mm;
    }
}

void PololuController::set_max_rate(float rate_mm_sec) {
    if (rate_mm_sec > 0) {
        config_.max_rate_mm_sec = rate_mm_sec;
    }
}

void PololuController::set_acceleration(float accel_mm_sec2) {
    if (accel_mm_sec2 > 0) {
        config_.acceleration_mm_sec2 = accel_mm_sec2;
    }
}

void PololuController::step(int steps) {
    // Implement step pulse generation
    // In real LPC1769 code, this would toggle the step_pin
    // with appropriate timing based on max_rate and acceleration
    (void)steps; // suppress unused warning
    // Pulse: step_pin high -> delay -> step_pin low -> delay
    // Delay calculated from max_rate_mm_sec and steps_per_mm
}

void PololuController::set_direction(bool clockwise) {
    direction_ = clockwise;
}

void PololuController::set_enabled(bool enabled) {
    enabled_ = enabled;
    // In real implementation: enable_pin high/low
}

float PololuController::get_position() const {
    return position_mm_;
}

std::string PololuController::get_name() const {
    return name_;
}

float PololuController::steps_to_mm(long steps) const {
    if (config_.steps_per_mm > 0) {
        return static_cast<float>(steps) / config_.steps_per_mm;
    }
    return 0.0F;
}

long PololuController::mm_to_steps(float mm) const {
    if (config_.steps_per_mm > 0) {
        return static_cast<long>(mm * config_.steps_per_mm);
    }
    return 0;
}

void PololuController::move_to(float target_x, float target_y, float target_z) {
    // Calculate moves for each axis
    // In a CNC with 5 pololu drivers, we have X, Y, Z, and possibly A/B axes
    // for pick-and-place conversion

    // For now, move X and Y (primary CNC axes)
    // Z could be for component height or pick-up position
    float dx = target_x - position_mm_;
    float dy = target_y - position_mm_; // simplified - would need separate Y position

    // Convert to steps
    long steps_x = mm_to_steps(dx);
    long steps_y = mm_to_steps(dy); // would need proper Y position tracking

    // Step the motors
    if (steps_x != 0) step(steps_x);
    if (steps_y != 0) step(steps_y);

    position_mm_ = target_x; // simplified position tracking
}

void PololuController::home_axes() {
    // Home all axes by moving until limit switch
    // Implementation depends on endstop hardware
    (void)0; // suppress unused
}

} // namespace CNC