#ifndef ARM_CONTROLLER_H
#define ARM_CONTROLLER_H

#include <string>
#include <vector>
#include <cstdint>
#include <algorithm>
#include "pololu_controller.h"
#include "nc_parser.h"
#include "config.h"

namespace CNC {

//! Controller modes
enum ControllerMode {
    CNC_MODE,
    PNP_MODE
};

//! Optimized component order result
//! \brief Result of component reordering optimization
struct ComponentOrder {
    int* new_order;          //!< Index mapping: new_order[i] = original component index
    int count;               //!< Number of components reordered
    float total_distance;    //!< Total optimized travel distance (mm)
};

//! Status information for the arm controller
struct ArmControllerStatus {
    ControllerMode mode;
    bool pnp_mode;
    float current_x;
    float current_y;
    float current_z;
    bool controllers_initialized;
};

//! Configuration structure for Pick-and-Place arm
/*!
 * \note This struct is defined in config.h; included for completeness.
 */

class ArmController {
public:
    ArmController();
    ~ArmController();

    // Initialize arm controller with configuration
    bool init(const PickPlaceSettings& config);

    // Switch between CNC mode and Pick-and-Place mode
    void set_mode(bool pnp_mode);

    // Get current mode
    bool is_pnp_mode() const;

    // Get controller status
    ArmControllerStatus get_status() const;

    // Move to a component position from NC file
    bool move_to_component(const NCComponent& component);

    // Move to home position
    void move_to_home();

    // Pick up a component
    void pick_component();

    // Place a component
    void place_component();

    // Generate a complete pick-and-place cycle from component data
    void cycle_component(const NCComponent& component);

//! Optimize component pick order using Nearest Neighbor algorithm
//! \brief Reorders components to minimize total travel distance between pick locations
//! \param components Array of components to optimize
//! \param count Number of components in array
//! \return ComponentOrder with new ordering and total distance estimate
ComponentOrder optimize_component_order(const NCComponent* components, int count);

    // Get current position as string
    std::string get_position() const;

    // Set pololu controllers for each axis
    void set_pololu_controllers(
        PololuController* x,
        PololuController* y,
        PololuController* z);

private:
    PickPlaceSettings config_;
    ControllerMode mode_;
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