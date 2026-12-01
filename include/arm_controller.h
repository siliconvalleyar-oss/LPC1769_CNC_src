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

//! PNP state machine states
//! \brief States for intelligent PnP operation
enum PNPState {
    PNP_IDLE = 0,          //!< System idle, waiting for command
    PNP_SCANNING,         //!< Scanning for component positions
    PNP_PICKING,          //!< Picking component from feeder
    PNP_PLACING,          //!< Placing component on PCB
    PNP_RETURN_HOME,      //!< Returning to home position
    PNP_ERROR             //!< Error state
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

//! UART received component position data
//! \brief Data structure for component positions received via UART from Raspberry Pi
typedef struct {
    float x;            //!< X position in mm
    float y;            //!< Y position in mm
    float z;            //!< Z position in mm
    char ref_des[16];   //!< Reference designator (e.g., "R1", "C1")
    bool valid;         //!< Whether the data is valid/reliable
} UARTComponentPosition;

//! Motorized tape feeder configuration
//! \brief Configuration for motorized component tape feeders
typedef struct {
    bool enabled;          //!< Whether feeder mode is active
    int feeder_count;      //!< Number of feeders available
    float feeder_pitch;    //!< Pitch between components on tape (mm)
    int current_feeder;    //!< Currently active feeder index
    float feed_speed;      //!< Feed speed in mm/sec
    bool tape_present;     //!< Whether tape is detected/present
} MotorizedFeederConfig;

//! Motorized tape feeder status
//! \brief Status information for the motorized feeder system
typedef struct {
    bool enabled;          //!< Whether feeder mode is active
    int current_position;  //!< Current feeder position index
    float current_x;       //!< Current X position from feeder
    float current_y;       //!< Current Y position from feeder
    bool tape_loaded;      //!< Whether tape is loaded
    int components_remaining; //!< Components remaining on current feeder
} MotorizedFeederStatus;

//! LED indicator for component capture
//! \brief Controls an LED to indicate component pickup status
typedef struct {
    bool enabled;           //!< Whether LED control is active
    int gpio_pin;          //!< GPIO pin connected to LED
    bool last_state;       //!< Last LED state (for toggling)
} LedIndicator;

//! Optimized component order result
//! \brief Result of component reordering optimization
struct ComponentOrder {
    int* new_order;          //!< Index mapping: new_order[i] = original component index
    int count;               //!< Number of components reordered
    float total_distance;    //!< Total optimized travel distance (mm)
};

//! Intelligent PnP system state
//! \brief Current state and data for the PnP system
typedef struct {
    PNPState state;         //!< Current PnP state
    int current_component; //!< Index of current component being processed
    float component_x, y, z; //!< Current component position
    bool tool_changed;      //!< Whether tool was changed since last operation
    float pick_height;      //!< Height for picking components
    float place_height;     //!< Height for placing components
    ComponentOrder optimized_order; //!< Optimized component pick order
    UARTComponentPosition uart_positions[10]; //!< UART-received component positions
    int uart_component_count; //!< Number of valid UART positions
    MotorizedFeederStatus feeder_status; //!< Motorized feeder status
} PNPSystem;

//! Global PnP system state
//! \brief Intelligent PnP system configuration and state
//! \note This is global so it can be accessed from main loop and arm_controller
extern PNPSystem pnp_system;

//! Default motorized feeder configuration
//! \brief Pre-configured feeder settings for common component tape pitches
static MotorizedFeederConfig default_feeder_config = {
    .enabled = false,
    .feeder_count = 4,
    .feeder_pitch = 12.0f,    //!< Default 12mm pitch for standard tape
    .current_feeder = 0,
    .feed_speed = 25.0f,      //!< Default feed speed 25mm/sec
    .tape_present = false
};

//! Default feeder status
//! \brief Default feeder status initialization
static MotorizedFeederStatus default_feeder_status = {
    .enabled = false,
    .current_position = 0,
    .current_x = 0.0F,
    .current_y = 0.0F,
    .tape_loaded = false,
    .components_remaining = 0
};

//! ArmController class with enhanced PnP capabilities
//! \brief ARM Cortex-M3 based CNC/Pick-and-Place controller
//! \features UART communication, motorized feeder support, path optimization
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

    // Get current position as string
    std::string get_position() const;

    // Set pololu controllers for each axis
    void set_pololu_controllers(
        PololuController* x,
        PololuController* y,
        PololuController* z);

    // **NEW**: Receive and process UART component positions
    //! \brief Process UART-received component position data
    //! \param position The component position data received from Raspberry Pi
    //! \note Updates internal state and marks component as ready for pickup
    void process_uart_position(const UARTComponentPosition& position);

    // **NEW**: Motorized feeder control
    //! \brief Advance feeder to next component
    //! \return True if successful, false if no more components
    bool advance_feeder();

    //! \brief Set feeder configuration
    //! \param config The feeder configuration to use
    void set_feeder_config(const MotorizedFeederConfig& config);

    //! \brief Get current feeder status
    //! \return Current feeder status structure
    MotorizedFeederStatus get_feeder_status() const;

    //! **NEW**: Calculate next component position considering feeder state
    //! \param[out] x X position output
    //! \param[out] y Y position output
    //! \param[out] z Z position output
    //! \return True if valid position available
    bool get_next_component_position(float* x, float* y, float* z);

    //! **NEW**: LED indicator control for component capture
    //! \brief Turn LED on to indicate component pickup
    //! \param led LED indicator structure
    void set_led_indicator(LedIndicator* led);

    //! \brief Process LED indicator state
    //! \param led LED indicator structure
    void process_led_indicator(LedIndicator* led);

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
    
    // **NEW**: UART component position buffer
    UARTComponentPosition uart_position_buffer[10];
    int uart_position_count;
    
    // **NEW**: Motorized feeder management
    MotorizedFeederConfig feeder_config_;
    MotorizedFeederStatus feeder_status_;
    
    // **NEW**: LED indicator for component capture
    LedIndicator led_indicator_;
};

} // namespace CNC

#endif // ARM_CONTROLLER_H