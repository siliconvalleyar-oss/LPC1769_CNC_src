/*
 * LPC1769 CNC/Pick-and-Place Firmware
 * Minimal entry point
 * Based on lcpxpresso GCC ARM cross-compiler
 * Inspired by Smoothieware makefile patterns and Marlin firmware analysis
 */

// NC Parser demonstration module
#include "nc_parser.h"
#include "pololu_controller.h"
#include "arm_controller.h"
#include "config.h"
#include <iostream>

/* Example NC content for demonstration */
const char nc_content[] =
    "G21 ; Metric units\n"
    "G17 ; XY plane\n"
    "G0 X0 Y0 ; Go to origin\n"
    "G1 X10 Y10 F1000 ; Linear move to X10 Y10\n"
    "G1 X20 Y20 F1000 ; Linear move to X20 Y20\n"
    "R1 Top ; Component at R1 top side\n"
    "R2 Bottom ; Component at R2 bottom side\n"
    "S45 ; Rotation 45 degrees\n";

namespace CNC {

class CNCFirmware {
public:
    CNCFirmware() : parser_(), arm_controller_(), pololu_controllers_{nullptr, nullptr, nullptr} {}

    bool init() {
        // Initialize NC Parser
        if (!parser_.parse_file(nc_content)) {
            return false;
        }

        // Get parsed data - used for summary
        const NCFileData& data = parser_.get_data();

        // Initialize Pololu controllers using default settings from config.h
        if (!pololu_controllers_[0]) {
            pololu_controllers_[0] = new PololuController();
            PololuConfig x_config = {
                DEFAULT_POLOLU_SETTINGS[0].name,
                DEFAULT_POLOLU_SETTINGS[0].step_pin,
                DEFAULT_POLOLU_SETTINGS[0].dir_pin,
                DEFAULT_POLOLU_SETTINGS[0].enable_pin,
                DEFAULT_POLOLU_SETTINGS[0].steps_per_mm,
                DEFAULT_POLOLU_SETTINGS[0].max_rate_mm_sec,
                DEFAULT_POLOLU_SETTINGS[0].acceleration_mm_sec2,
                DEFAULT_POLOLU_SETTINGS[0].microsteps
            };
            pololu_controllers_[0]->init(x_config, 0);
        }
        if (!pololu_controllers_[1]) {
            pololu_controllers_[1] = new PololuController();
            PololuConfig y_config = {
                DEFAULT_POLOLU_SETTINGS[1].name,
                DEFAULT_POLOLU_SETTINGS[1].step_pin,
                DEFAULT_POLOLU_SETTINGS[1].dir_pin,
                DEFAULT_POLOLU_SETTINGS[1].enable_pin,
                DEFAULT_POLOLU_SETTINGS[1].steps_per_mm,
                DEFAULT_POLOLU_SETTINGS[1].max_rate_mm_sec,
                DEFAULT_POLOLU_SETTINGS[1].acceleration_mm_sec2,
                DEFAULT_POLOLU_SETTINGS[1].microsteps
            };
            pololu_controllers_[1]->init(y_config, 1);
        }
        if (!pololu_controllers_[2]) {
            pololu_controllers_[2] = new PololuController();
            PololuConfig z_config = {
                DEFAULT_POLOLU_SETTINGS[2].name,
                DEFAULT_POLOLU_SETTINGS[2].step_pin,
                DEFAULT_POLOLU_SETTINGS[2].dir_pin,
                DEFAULT_POLOLU_SETTINGS[2].enable_pin,
                DEFAULT_POLOLU_SETTINGS[2].steps_per_mm,
                DEFAULT_POLOLU_SETTINGS[2].max_rate_mm_sec,
                DEFAULT_POLOLU_SETTINGS[2].acceleration_mm_sec2,
                DEFAULT_POLOLU_SETTINGS[2].microsteps
            };
            pololu_controllers_[2]->init(z_config, 2);
        }

        // Set up arm controller with pololu controllers
        // Note: arm_controller.set_pololu_controllers expects PololuController*
        arm_controller_.set_pololu_controllers(
            pololu_controllers_[0],
            pololu_controllers_[1],
            pololu_controllers_[2]);

        // Initialize arm controller with default PnP config
        PickPlaceSettings pnp_config = DEFAULT_PICK_PLACE_SETTINGS;
        arm_controller_.init(pnp_config);
        arm_controller_.set_mode(true);  // Switch to PnP mode

        return true;
    }

    void run() {
        // Main loop - process parsed data
        const NCFileData& data = parser_.get_data();

        // Print summary
        std::cout << "NC Parser Summary:" << std::endl;
        std::cout << "  Lines parsed: " << data.gcode_line_count << std::endl;
        std::cout << "  Moves found: " << data.move_count << std::endl;
        std::cout << "  Components found: " << (int)data.component_count << std::endl;
        std::cout << "  Metric units: " << (data.metric ? "yes" : "no") << std::endl;
        std::cout << "  Feed rate multiplier: " << data.feed_rate_multiplier << std::endl;

        // Extract components for pick-and-place
        NCComponent components[10];
        int num_components = parser_.get_components(components, 10);

        std::cout << "  Components extracted: " << num_components << std::endl;

        // Move to each component in PnP mode
        for (int i = 0; i < num_components; i++) {
            std::cout << "  Moving to component " << i << ": "
                      << "X=" << components[i].position[0]
                      << " Y=" << components[i].position[1]
                      << " Ref=" << components[i].reference << std::endl;

            if (arm_controller_.move_to_component(components[i])) {
                std::cout << "    Position: " << arm_controller_.get_position() << std::endl;
                arm_controller_.pick_component();
                std::cout << "    Component picked!" << std::endl;
                arm_controller_.place_component();
                std::cout << "    Component placed!" << std::endl;
            }
        }

        // Return to home
        arm_controller_.move_to_home();
        std::cout << "Returned to home position." << std::endl;
    }

    ~CNCFirmware() {
        // Clean up pololu controllers
        for (auto* ctrl : pololu_controllers_) {
            if (ctrl) delete ctrl;
        }
    }

private:
    NCParser parser_;
    ArmController arm_controller_;
    PololuController* pololu_controllers_[3];
};

} // namespace CNC

int main(void) {
    /* NC Parser demonstration */
    CNC::CNCFirmware firmware;

    /* Initialize firmware */
    if (!firmware.init()) {
        /* Init failed */
        return 1;
    }

    /* Run main loop */
    firmware.run();

    return 0;
}