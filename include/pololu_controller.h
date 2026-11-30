#ifndef POLOLU_CONTROLLER_H
#define POLOLU_CONTROLLER_H

#include <string>
#include <vector>
#include <cstdint>

namespace CNC {

struct PololuConfig {
    std::string name;
    uint8_t step_pin;
    uint8_t dir_pin;
    uint8_t enable_pin;
    float steps_per_mm;
    float max_rate_mm_sec;  // max speed in mm/sec
    float acceleration_mm_sec2; // acceleration in mm/s^2
    float microsteps;       // microstepping setting (1, 2, 4, 8, 16, 32)
};

class PololuController {
public:
    PololuController();
    ~PololuController();

    // Initialize a pololu stepper motor
    bool init(const PololuConfig& config, uint8_t motor_index);

    // Set stepper motor steps per mm
    void set_steps_per_mm(float steps_per_mm);

    // Set max rate (speed)
    void set_max_rate(float rate_mm_sec);

    // Set acceleration
    void set_acceleration(float accel_mm_sec2);

    // Step the motor by a given number of steps
    void step(int steps);

    // Set direction
    void set_direction(bool clockwise);

    // Enable/disable the motor
    void set_enabled(bool enabled);

    // Get current position (in mm)
    float get_position() const;

    // Get motor name
    std::string get_name() const;

    // Generate a move to a target position
    void move_to(float target_x, float target_y, float target_z);

    // Home all axes
    void home_axes();

    // Convert steps to mm
    float steps_to_mm(long steps) const;

    // Convert mm to steps
    long mm_to_steps(float mm) const;

private:
    PololuConfig config_;
    std::string name_;
    float position_mm_;
    bool enabled_;
    bool direction_;  // true = clockwise, false = counter-clockwise
};

} // namespace CNC

#endif // POLOLU_CONTROLLER_H