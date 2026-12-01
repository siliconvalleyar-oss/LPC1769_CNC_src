#include "arm_controller.h"
#include "nc_parser.h"
#include <cmath>
#include <iostream>

using namespace CNC;

ArmController::ArmController()
    : pnp_mode_(false),
      current_x_(0.0F),
      current_y_(0.0F),
      current_z_(0.0F),
      x_controller_(nullptr),
      y_controller_(nullptr),
      z_controller_(nullptr),
      uart_position_count(0) {
}

ArmController::~ArmController() {}

bool ArmController::init(const PickPlaceSettings& config) {
    config_ = config;
    mode_ = ControllerMode::CNC_MODE;
    pnp_mode_ = false;
    current_x_ = 0.0F;
    current_y_ = 0.0F;
    current_z_ = 0.0F;

    // Validate configuration
    if (config_.component_clearance <= 0) {
        config_.component_clearance = 5.0F;  // 5mm default clearance
    }
    if (config_.pick_height <= 0) {
        config_.pick_height = 10.0F;  // 10mm default pick height
    }
    if (config_.place_height <= 0) {
        config_.place_height = 10.0F;  // 10mm default place height
    }

    // Initialize feeder config to defaults
    feeder_config_ = default_feeder_config;
    feeder_status_ = default_feeder_status;

    return true;
}

void ArmController::set_mode(bool pnp_mode) {
    pnp_mode_ = pnp_mode;
    mode_ = pnp_mode ? ControllerMode::PNP_MODE : ControllerMode::CNC_MODE;
}

bool ArmController::is_pnp_mode() const {
    return pnp_mode_;
}

ArmControllerStatus ArmController::get_status() const {
    ArmControllerStatus status;
    status.mode = mode_;
    status.current_x = current_x_;
    status.current_y = current_y_;
    status.current_z = current_z_;
    status.controllers_initialized = (x_controller_ != nullptr && y_controller_ != nullptr && z_controller_ != nullptr);
    return status;
}

bool ArmController::move_to_component(const NCComponent& component) {
    if (pnp_mode_) {
        // Pick-and-place mode: move to component position with proper clearance
        float target_x = component.position[0];
        float target_y = component.position[1];
        float target_z = current_z_; // Start at current Z

        // Raise to clearance height first
        target_z += config_.component_clearance;

        // Move to pick position height
        target_z = config_.pick_height;

        // Move to X,Y position
        // Using pololu controllers
        if (x_controller_) {
            x_controller_->move_to(target_x, target_y, target_z);
        }
        if (y_controller_) {
            y_controller_->move_to(target_x, target_y, target_z);
        }

        // Lower to pick height
        target_z = config_.pick_height - config_.component_clearance;

        // Update current position
        current_x_ = target_x;
        current_y_ = target_y;
        current_z_ = target_z;

        return true;
    } else {
        // CNC mode: direct move
        if (x_controller_) {
            x_controller_->move_to(component.position[0], component.position[1], component.position[2]);
        }
        if (y_controller_) {
            y_controller_->move_to(component.position[0], component.position[1], component.position[2]);
        }
        current_x_ = component.position[0];
        current_y_ = component.position[1];
        current_z_ = component.position[2];
        return true;
    }
}

void ArmController::move_to_home() {
    // Move to home position defined in config
    if (config_.home_position.empty()) {
        // Default home at 0,0,0
        if (x_controller_) x_controller_->move_to(0, 0, 0);
        if (y_controller_) y_controller_->move_to(0, 0, 0);
        if (z_controller_) z_controller_->move_to(0, 0, 0);
    } else {
        // Parse home position string "X:Y:Z" or similar
        // For now, just go to origin
        if (x_controller_) x_controller_->move_to(0, 0, 0);
        if (y_controller_) y_controller_->move_to(0, 0, 0);
        if (z_controller_) z_controller_->move_to(0, 0, 0);
    }
    current_x_ = 0.0F;
    current_y_ = 0.0F;
    current_z_ = 0.0F;
}

void ArmController::pick_component() {
    // Move to pick position with component clearance
    if (z_controller_) {
        z_controller_->move_to(current_x_, current_y_, config_.pick_height);
    }
    // Engage pick mechanism (solenoid, vacuum, etc.)
    // In real implementation: activate pick mechanism
}

void ArmController::place_component() {
    // Move to place height
    if (z_controller_) {
        z_controller_->move_to(current_x_, current_y_, config_.place_height);
    }
    // Disengage pick mechanism
    // In real implementation: deactivate pick mechanism
    // Move to place position
    if (x_controller_) {
        x_controller_->move_to(current_x_, current_y_, config_.place_height - config_.component_clearance);
    }
    if (y_controller_) {
        y_controller_->move_to(current_x_, current_y_, config_.place_height - config_.component_clearance);
    }
    // Update position
    current_z_ = config_.place_height - config_.component_clearance;
}

void ArmController::cycle_component(const NCComponent& component) {
    // Complete pick-and-place cycle:
    // 1. Move to component position
    // 2. Pick up component
    // 3. Move to place position
    // 4. Place component

    move_to_component(component);
    pick_component();

    // Move to place position (could be different location)
    // For now, use component's reference designator as target
    NCComponent place_comp = component;
    place_comp.position[0] += 10.0F;  // Offset for next component
    place_comp.position[1] += 10.0F;

    move_to_component(place_comp);
    place_component();

    // Return to home
    move_to_home();
}

std::string ArmController::get_position() const {
    return "X: " + std::to_string(current_x_) +
           " Y: " + std::to_string(current_y_) +
           " Z: " + std::to_string(current_z_);
}

void ArmController::set_pololu_controllers(
    PololuController* x,
    PololuController* y,
    PololuController* z) {

    x_controller_ = x;
    y_controller_ = y;
    z_controller_ = z;
}

//! **NEW**: Receive and process UART component position data
//! \brief Process UART-received component position data
//! \param position The component position data received from Raspberry Pi
//! \note Updates internal state and marks component as ready for pickup
void ArmController::process_uart_position(const UARTComponentPosition& position) {
    // Add to buffer if there's room
    if (uart_position_count < 10) {
        uart_position_buffer[uart_position_count++] = position;
    }
}

//! **NEW**: Motorized feeder control - advance to next component
//! \brief Advance feeder to next component
//! \return True if successful, false if no more components
bool ArmController::advance_feeder() {
    if (!feeder_config_.enabled) {
        return false;
    }

    // Move to next feeder position
    feeder_status_.current_position++;
    feeder_status_.components_remaining--;

    // Check if tape is still present
    if (feeder_status_.current_position >= feeder_config_.feeder_count) {
        feeder_status_.tape_loaded = false;
        return false;
    }

    // Calculate position based on feeder pitch
    feeder_status_.current_x = feeder_config_.feeder_pitch * feeder_status_.current_position;
    feeder_status_.current_y = 0.0F;
    feeder_status_.tape_loaded = true;

    return true;
}

//! **NEW**: Set feeder configuration
//! \brief Configure the motorized tape feeder settings
//! \param config The feeder configuration to use
void ArmController::set_feeder_config(const MotorizedFeederConfig& config) {
    feeder_config_ = config;
    feeder_status_ = default_feeder_status;
    feeder_status_.enabled = config.enabled;
}

//! **NEW**: Get current feeder status
//! \brief Get current feeder status information
//! \return Current feeder status structure
MotorizedFeederStatus ArmController::get_feeder_status() const {
    return feeder_status_;
}

//! **NEW**: Calculate next component position considering feeder state
//! \param[out] x X position output
//! \param[out] y Y position output
//! \param[out] z Z position output
//! \return True if valid position available
bool ArmController::get_next_component_position(float* x, float* y, float* z) {
    if (!feeder_status_.enabled || !feeder_status_.tape_loaded || feeder_status_.components_remaining <= 0) {
        return false;
    }

    *x = feeder_status_.current_x;
    *y = feeder_status_.current_y;
    *z = 0.0F;  // Z will be handled by PnP code
    return true;
}