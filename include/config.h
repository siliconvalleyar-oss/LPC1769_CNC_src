#include <array>
#include <string>
#include <vector>
#include <cstdint>

#ifndef CONFIG_H
#define CONFIG_H

namespace CNC {

//! CNC Machine Configuration
/*!
 * Configuration for a 5-pololu stepper CNC controller
 * convertible to pick-and-place operation.
 *
 * Hardware: NXP LPC1769 ARM Cortex-M3
 * Stepper Drivers: 5 x Pololu A4988 or similar
 * Axes: X, Y, Z (CNC) + A, B (Pick-and-Place conversion)
 */

//! Number of Pololu stepper drivers (X, Y, Z + extra for PnP)
constexpr int NUM_POLOLU_CONTROLLERS = 5;

//! Default axis steps per mm (varies by motor/lead-screw)
constexpr float DEFAULT_STEPS_PER_MM = 80.0F;

//! Default maximum speed in mm/sec
constexpr float DEFAULT_MAX_RATE_MM_SEC = 10.0F;

//! Default acceleration in mm/s^2
constexpr float DEFAULT_ACCELERATION_MM_SEC2 = 100.0F;

//! Default microstepping setting (1, 2, 4, 8, 16, 32)
constexpr float DEFAULT_MICROSTEPS = 16.0F;

//! Default feed rate multiplier for NC parsing
constexpr float DEFAULT_FEED_RATE_MULTIPLIER = 1000.0F;

//! CNC mode: false = pure CNC movement, true = PnP convertible
constexpr bool DEFAULT_CONVERTIBLE_TO_PNP = true;

//! Number of controllable axes in CNC mode
constexpr int CNC_AXIS_COUNT = 3;  // X, Y, Z

//! Number of axes in Pick-and-Place mode (includes arm axes)
constexpr int PNP_AXIS_COUNT = 5;  // X, Y, Z, A (rotation), B (gripper)

//! Configuration structure for Pololu stepper
struct PololuSettings {
    std::string name;           //!< Controller name/identifier
    uint8_t step_pin;           //!< GPIO step pin
    uint8_t dir_pin;            //!< GPIO direction pin
    uint8_t enable_pin;         //!< GPIO enable pin
    float steps_per_mm;         //!< Steps per millimeter
    float max_rate_mm_sec;      //!< Maximum speed in mm/sec
    float acceleration_mm_sec2; //!< Acceleration in mm/s^2
    float microsteps;           //!< Microstepping setting
};

//! Configuration structure for Pick-and-Place arm
struct PickPlaceSettings {
    std::string home_position;      //!< Home X:Y:Z coordinates
    std::string pick_position;      //!< Pick-up X:Y:Z coordinates
    std::string place_position;     //!< Place X:Y:Z coordinates
    float component_clearance;      //!< Clearance height above components (mm)
    float pick_height;              //!< Height for picking up component (mm)
    float place_height;             //!< Height for placing component (mm)
    bool convertible_to_cnc;        //!< Can switch between CNC and PnP mode
};

//! Default Pololu settings for 5 axes
/*!
 * Default settings assuming common Pololu A4988 drivers with 1/16 microstepping,
 * 1.8° stepper motors, and typical lead screw/belt configurations.
 */
const std::array<PololuSettings, NUM_POLOLU_CONTROLLERS> DEFAULT_POLOLU_SETTINGS = {{
    {"pololu_x", 0, 1, 2, 80.0F, 10.0F, 100.0F, 16.0F},
    {"pololu_y", 3, 4, 5, 80.0F, 10.0F, 100.0F, 16.0F},
    {"pololu_z", 6, 7, 8, 400.0F, 5.0F, 50.0F, 16.0F},
    {"pololu_a", 9, 10, 11, 80.0F, 5.0F, 50.0F, 16.0F},  // Rotation axis
    {"pololu_b", 12, 13, 14, 80.0F, 5.0F, 50.0F, 16.0F}   // Gripper/arm axis
}};

//! Default Pick-and-Place settings
const PickPlaceSettings DEFAULT_PICK_PLACE_SETTINGS = {
    .home_position = "0:0:0",
    .pick_position = "0:0:10",
    .place_position = "10:10:10",
    .component_clearance = 5.0F,
    .pick_height = 10.0F,
    .place_height = 10.0F,
    .convertible_to_cnc = true
};

//! Read NC/GCode file from path
/*!
 * \param path File path to NC file
 * \return Parsed NC file data, empty if file cannot be read
 */
NCFileData read_nc_file(const std::string& path);

//! Extract component positions from parsed NC data
/*!
 * \param data Parsed NC file data
 * \return Vector of component placements suitable for pick-and-place
 */
std::vector<NCComponent> extract_components(const NCFileData& data);

//! Convert NC moves to pololu stepper commands
/*!
 * \param moves Parsed movement points from NC file
 * \param controllers Array of pololu controllers for each axis
 * \param mode CNC (false) or PnP (true) mode
 */
void moves_to_stepper_commands(
    const std::vector<NCPoint>& moves,
    PololuController* controllers[3],
    bool pnp_mode = false);

} // namespace CNC

#endif // CONFIG_H