#ifndef ARM_CONTROLLER_H
#define ARM_CONTROLLER_H

#include <string>
#include <vector>
#include <cstdint>
#include "pololu_controller.h"
#include "nc_parser.h"

namespace CNC {

struct PickPlaceConfig {
    std::string home_position;     // Home X,Y,Z coordinates
    std::string pick_position;     // Pick-up position
    std::string place_position;    // Place position
    float component_clearance;     // Clearance height above components
    float pick_height;             // Height for picking up component
    float place_height;            // Height for placing component
    bool convertible_to_cnc;     // Can switch between CNC and PnP mode
};

class ArmController {
public:
    ArmController();
    ~ArmController();

    // Initialize arm controller with configuration
    bool init(const PickPlaceConfig& config);

    // Switch between CNC mode and Pick-and-Place mode
    void set_mode(bool pnp_mode);

    // Get current mode
    bool is_pnp_mode() const;

    // Move to a component position from NC file
    bool move_to_component(const CNC::NCComponent& component);

    // Move to home position
    void move_to_home();

    // Pick up a component
    void pick_component();

    // Place a component
    void place_component();

    // Generate a complete pick-and-place cycle from component data
    void cycle_component(const CNC::NCComponent& component);

    // Get current position
    std::string get_position() const;

    // Set pololu controllers for each axis
    void set_pololu_controllers(
        PololuController* x_controller,
        PololuController* y_controller,
        PololuController* z_controller);

private:
    PickPlaceConfig config_;
    bool pnp_mode_;
    float current_x_;
    float current_y_;
    float current_z_;
    PololuController* x_controller_;
    PololuController* y_controller_;
    PololuController* z_controller_;
};

} // namespace CNC

#endif // ARM_CONTROLLER_H