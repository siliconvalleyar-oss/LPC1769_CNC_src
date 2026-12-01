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
      z_controller_(nullptr) {}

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

    return true;
}

void ArmController::set_mode(bool pnp_mode) {
    pnp_mode_ = pnp_mode;
    mode_ = pnp_mode ? ControllerMode::PNP_MODE : ControllerMode::CNC_MODE;
    // When switching modes, adjust controller behavior
    if (pnp_mode_) {
        // PnP mode: slower more precise movements, component alignment
    } else {
        // CNC mode: faster continuous movement
    }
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

//! Nearest Neighbor optimization of component pick order
//! \brief Reorders components to minimize total travel distance
//! \param components Array of components to optimize
//! \param count Number of components in array
//! \return ComponentOrder with new ordering and total distance estimate
ComponentOrder ArmController::optimize_component_order(const NCComponent* components, int count) {
    ComponentOrder order;
    order.count = count;
    order.new_order = new (std::nothrow) int[count];
    if (!order.new_order) {
        order.total_distance = 0.0F;
        return order;
    }

    // Track which components have been visited
    std::vector<bool> visited(count, false);
    order.new_order[0] = 0;
    visited[0] = true;

    // Start from first component position
    float current_x = components[0].position[0];
    float current_y = components[0].position[1];
    order.total_distance = 0.0F;

    // Nearest Neighbor algorithm
    for (int i = 1; i < count; i++) {
        // Find nearest unvisited component
        int nearest = -1;
        float min_dist = 1e6F;

        for (int j = 0; j < count; j++) {
            if (!visited[j]) {
                float dx = components[j].position[0] - current_x;
                float dy = components[j].position[1] - current_y;
                float dist = std::sqrt(dx * dx + dy * dy);
                if (dist < min_dist) {
                    min_dist = dist;
                    nearest = j;
                }
            }
        }

        if (nearest >= 0) {
            order.new_order[i] = nearest;
            visited[nearest] = true;
            order.total_distance += min_dist;
            current_x = components[nearest].position[0];
            current_y = components[nearest].position[1];
        } else {
            // Fallback: remaining unvisited components
            for (int j = 0; j < count; j++) {
                if (!visited[j]) {
                    order.new_order[i] = j;
                    visited[j] = true;
                    break;
                }
            }
        }
    }

    return order;
}