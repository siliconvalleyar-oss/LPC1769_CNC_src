// LPC1769 CNC/Pick-and-Place Firmware
// Main entry point for ARM Cortex-M3
// Based on lpcxpresso GCC ARM cross-compiler patterns

#include "arm_controller.h"
#include "nc_parser.h"
#include "config.h"

//! Tool definition with position and offsets
//! \brief Structure defining a cutting tool with its position and offsets
typedef struct {
    char name[16];          //!< Tool designator (e.g., "1/4 end mill")
    float diameter;         //!< Tool diameter in mm
    float x_offset;         //!< X-axis offset from machine zero
    float y_offset;         //!< Y-axis offset from machine zero
    float z_offset;         //!< Z-axis offset from machine zero
    float wear_x;           //!< X-axis wear compensation
    float wear_y;           //!< Y-axis wear compensation
    float wear_z;           //!< Z-axis wear compensation
} ToolDef;

//! Default tool definitions with 6 tool positions
//! \brief Pre-configured tool positions with diameters and offsets
static ToolDef tools[6] = {
    {"1/8 end mill", 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    {"1/4 end mill", 6.0f, 25.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    {"1/2 end mill", 12.0f, 50.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    {"3/8 ball nose", 10.0f, 12.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    {"1/4 ball nose", 6.0f, 25.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    {"core box 10mm", 10.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}
};

//! Current selected tool index
//! \brief Index into the tools array for the currently active tool
static int current_tool = 0;

//! Machine position tracking
//! \brief Current X, Y, Z machine coordinates
static float machine_x = 0.0F;
static float machine_y = 0.0F;
static float machine_z = 0.0F;

//! Z-axis touch plate / probe configuration
//! \brief Settings for Z-touch plate probing
typedef struct {
    bool enabled;           //!< Whether Z-probe is active
    float trigger_height;   //!< Height at which probe triggers (mm)
    float retract_height;   //!< Height to retract after probe (mm)
    bool z_zero_set;        //!< Whether Z-zero has been set
} ZProbeConfig;

//! Global Z-probe configuration
//! \brief Configuration for Z-axis probing system
static ZProbeConfig z_probe = {
    .enabled = true,
    .trigger_height = -5.0f,   //!< Probe triggers at -5mm below current Z
    .retract_height = 5.0f,    //!< Retract 5mm after probe
    .z_zero_set = false
};

//! Dual PnP head configuration
//! \brief Configuration for two pick-and-place heads on same carriage
typedef struct {
    bool enabled;           //!< Whether dual-head mode is active
    float spacing;         //!< Fixed distance between head A and head B (mm)
    int active_head;       //!< Currently active head (0=head A, 1=head B)
    float head_a_position[3]; //!< X, Y, Z position of head A
    float head_b_position[3]; //!< X, Y, Z position of head B
} DualPnPConfig;

//! Global dual PnP configuration
//! \brief Dual head pick-and-place system configuration
static DualPnPConfig dual_pnp = {
    .enabled = false,
    .spacing = 25.0f,       //!< Default 25mm spacing between heads
    .active_head = 0,
    .head_a_position = {0.0f, 0.0f, 0.0f},
    .head_b_position = {25.0f, 0.0f, 0.0f}
};

//! UART communication with Raspberry Pi
//! \brief Structure for serial communication status and data
typedef struct {
    bool enabled;           //!< Whether UART communication is active
    bool raspberry_present; //!< Whether Raspberry Pi is connected
    float component_positions[6][3]; //!< SMD component positions {x, y, z} for 6 components
    int component_count;    //!< Number of components detected
    float last_rx_time;     //!< Last received time from Raspberry Pi
    float tx_timeout;       //!< TX timeout in seconds
} UARTComm;

//! Global UART communication state
//! \brief Communication state with Raspberry Pi for component positioning
static UARTComm uart_comm = {
    .enabled = false,
    .raspberry_present = false,
    .component_count = 0,
    .last_rx_time = 0.0f,
    .tx_timeout = 5.0f
};

//! Pick-and-Place state machine
//! \brief States for intelligent PnP operation
typedef enum {
    PNP_IDLE = 0,          //!< System idle, waiting for command
    PNP_SCANNING,         //!< Scanning for component positions
    PNP_PICKING,          //!< Picking component from feeder
    PNP_PLACING,          //!< Placing component on PCB
    PNP_RETURN_HOME,      //!< Returning to home position
    PNP_ERROR             //!< Error state
} PNPState;

//! Intelligent PnP system state
//! \brief Current state and data for the PnP system
typedef struct {
    PNPState state;         //!< Current PnP state
    int current_component; //!< Index of current component being processed
    float component_x, y, z; //!< Current component position
    bool tool_changed;      //!< Whether tool was changed since last operation
    float pick_height;      //!< Height for picking components
    float place_height;     //!< Height for placing components
    CNC::ComponentOrder optimized_order; //!< Optimized component pick order
} PNPSystem;

//! Global PnP system state
//! \brief Intelligent PnP system configuration and state
static PNPSystem pnp_system = {
    .state = PNP_IDLE,
    .current_component = 0,
    .pick_height = 5.0f,
    .place_height = 2.0f,
    .optimized_order = {{nullptr}, 0, 0.0f}
};

//! SMD Component definition
//! \brief Structure describing an SMD component to be placed
typedef struct {
    char ref_des[16];       //!< Reference designator (e.g., "R1", "C1")
    float position[3];      //!< X, Y, Z position in mm
    char designator[8];     //!< Component designator (e.g., "RES", "CAP")
    float value[4];         //!< Component value parameters
    bool placed;           //!< Whether component has been placed
} SMDComponent;

//! Pre-configured SMD components for demonstration
//! \brief Default component positions for pick-and-place
static SMDComponent smd_components[10] = {
    {"R1", {0.0f, 0.0f, 0.0f}, "RES", {220.0f, 0.0f, 0.0f, 0.0f}, false},
    {"C1", {10.0f, 0.0f, 0.0f}, "CAP", {10.0f, 0.0f, 0.0f, 0.0f}, false},
    {"R2", {20.0f, 0.0f, 0.0f}, "RES", {1000.0f, 0.0f, 0.0f, 0.0f}, false},
    {"C2", {30.0f, 0.0f, 0.0f}, "CAP", {100.0f, 0.0f, 0.0f, 0.0f}, false},
    {"U1", {0.0f, 20.0f, 0.0f}, "IC", {0.0f, 0.0f, 0.0f, 0.0f}, false},
    {"D1", {10.0f, 20.0f, 0.0f}, "LED", {0.0f, 0.0f, 0.0f, 0.0f}, false},
    {"R3", {20.0f, 20.0f, 0.0f}, "RES", {470.0f, 0.0f, 0.0f, 0.0f}, false},
    {"C3", {30.0f, 20.0f, 0.0f}, "CAP", {47.0f, 0.0f, 0.0f, 0.0f}, false},
    {"TP1", {0.0f, 30.0f, 0.0f}, "TEST", {0.0f, 0.0f, 0.0f, 0.0f}, false},
    {"TP2", {10.0f, 30.0f, 0.0f}, "TEST", {0.0f, 0.0f, 0.0f, 0.0f}, false}
};

//! Function prototypes
//! \brief Menu and system functions
static void show_main_menu(void);
static void show_tool_menu(void);
static void calculate_axis_offsets(float* x, float* y, float* z, int tool_index);
static void apply_tool_offsets(int tool_index);
static void process_tool_change(int tool_index);
static void handle_z_probe(void);
static void set_z_zero(void);
static void handle_uart_communication(void);
static void scan_piece_for_routing(void);
static void update_pnp_state(void);
static void intelligent_pick_place(void);
static void handle_dual_pnp_menu(void);
static void toggle_dual_pnp(void);

//! Arm controller instance (global for access from state functions)
//! \brief Main arm controller for CNC/PnP operations
CNC::ArmController arm_controller;

//! Main application entry point
//! \brief Firm initialization and main loop for CNC/PnP operations
//! \return int Exit code (0 for success)
int main(void) {
    // System initialization
    // Note: For LPC1769 with GCC, SystemInit() is typically
    // called from the startup file or board initialization

    // Initialize arm controller with default pick-and-place configuration
    CNC::PickPlaceSettings pnp_config = CNC::DEFAULT_PICK_PLACE_SETTINGS;
    if (!arm_controller.init(pnp_config)) {
        // Initialization failed - halt
        while (1) {
            // Error loop - LED or debug output would go here
        }
    }

    // Switch to Pick-and-Place mode
    arm_controller.set_mode(true);

    // Initialize dual PnP configuration
    // Default: two heads with 25mm spacing, head A active

    // Initialize UART communication (disabled by default, can be enabled via menu)
    // UART communication with Raspberry Pi for component positioning

    // Show main menu
    show_main_menu();

    // Main application loop
    while (1) {
        // Process intelligent PnP operations
        update_pnp_state();

        // Process intelligent pick-and-place
        intelligent_pick_place();

        // Handle UART communication with Raspberry Pi (periodic check)
        // This is non-blocking and runs in main loop
        // handle_uart_communication();

        // In a real application, you would process NC files,
        // handle component placement, or handle CNC toolpaths here
    }

    return 0;
}

//! Show main menu system
//! \brief Displays the main menu and handles user input for tool management,
//! Z-adjustment, PnP operations, dual-head configuration, and UART communication status
static void show_main_menu(void) {
    int choice;

    // TODO: Implement serial input reading for LPC1769
    // For now, demonstrate menu logic with default selections

    // Default to tool 1 for demonstration
    current_tool = 0;

    // Apply initial tool offsets
    apply_tool_offsets(current_tool);

    // Display current configuration including dual-PnP status
    // TODO: Implement serial LCD/console output for LPC1769
    // printf("=== CNC Tool Management ===\n");
    // printf("Current tool: %s\n", tools[current_tool].name);
    // printf("Diameter: %.2f mm\n", tools[current_tool].diameter);
    // printf("Position - X: %.2f, Y: %.2f, Z: %.2f\n",
    //       tools[current_tool].x_offset,
    //       tools[current_tool].y_offset,
    //       tools[current_tool].z_offset);

    // Display dual-PnP status
    // printf("=== Dual PnP Status ===\n");
    // printf("Dual-head mode: %s\n", dual_pnp.enabled ? "ENABLED" : "DISABLED");
    // printf("Active head: %s (Head %d)\n", 
    //        dual_pnp.active_head == 0 ? "Head A" : "Head B", dual_pnp.active_head + 1);
    // if (dual_pnp.enabled) {
    //     printf("Head A position - X: %.2f, Y: %.2f, Z: %.2f\n",
    //            dual_pnp.head_a_position[0], dual_pnp.head_a_position[1], dual_pnp.head_a_position[2]);
    //     printf("Head B position - X: %.2f, Y: %.2f, Z: %.2f\n",
    //            dual_pnp.head_b_position[0], dual_pnp.head_b_position[1], dual_pnp.head_b_position[2]);
    //     printf("Head spacing: %.1f mm\n", dual_pnp.spacing);
    // }

    // Display PnP and UART status
    // printf("=== System Status ===\n");
    // printf("PnP State: %s\n", (pnp_system.state == PNP_IDLE) ? "IDLE" : "ACTIVE");
    // printf("UART Enabled: %s\n", uart_comm.enabled ? "YES" : "NO");
    // printf("Raspberry Pi: %s\n", uart_comm.raspberry_present ? "CONNECTED" : "DISCONNECTED");
    // printf("Components detected: %d\n", uart_comm.component_count);
}

//! Show tool management menu
//! \brief Handles tool selection and offset adjustment
static void show_tool_menu(void) {
    int choice;

    // TODO: Implement serial input reading for LPC1769
    // For demonstration, simulate tool change

    // Calculate and display axis offsets for current tool
    float offset_x, offset_y, offset_z;
    calculate_axis_offsets(&offset_x, &offset_y, &offset_z, current_tool);

    // TODO: Implement serial LCD output
    // printf("=== Tool: %s ===\n", tools[current_tool].name);
    // printf("Diameter: %.2f mm\n", tools[current_tool].diameter);
    // printf("X offset: %.3f mm\n", offset_x);
    // printf("Y offset: %.3f mm\n", offset_y);
    // printf("Z offset: %.3f mm\n", offset_z);

    // Simulate tool change
    // TODO: Implement actual tool changer hardware interface
    // printf("Tool change executed for: %s\n", tools[current_tool].name);
}

//! Calculate axis offsets for a given tool
//! \brief Calculates the effective position offsets for a tool based on its definition
//! \param[out] x X-axis offset value
//! \param[out] y Y-axis offset value
//! \param[out] z Z-axis offset value
//! \param[in] tool_index Index into the tools array
static void calculate_axis_offsets(float* x, float* y, float* z, int tool_index) {
    // Start with base offsets from tool definition
    *x = tools[tool_index].x_offset;
    *y = tools[tool_index].y_offset;
    *z = tools[tool_index].z_offset;

    // Apply wear compensation
    *x += tools[tool_index].wear_x;
    *y += tools[tool_index].wear_y;
    *z += tools[tool_index].wear_z;

    // For milling operations, add tool radius compensation
    // The offset is the tool radius (diameter / 2)
    if (tools[tool_index].diameter > 0) {
        *x += tools[tool_index].diameter / 2.0F;  // X compensation = radius
        // Y offset remains as defined (table position)
    }
}

//! Apply tool offsets to the arm controller
//! \brief Applies the selected tool's offsets to the CNC/arm controller
//! \param[in] tool_index Index into the tools array for the tool to apply
static void apply_tool_offsets(int tool_index) {
    // Calculate effective offsets
    float offset_x, offset_y, offset_z;
    calculate_axis_offsets(&offset_x, &offset_y, &offset_z, tool_index);

    // TODO: Apply offsets to arm_controller or CNC controller
    // arm_controller.set_offsets(offset_x, offset_y, offset_z);

    // TODO: Store in system configuration for active tool
    // config.active_tool = tool_index;
    // config.tool_offsets.x = offset_x;
    // config.tool_offsets.y = offset_y;
    // config.tool_offsets.z = offset_z;

    // TODO: Save to EEPROM or persistent storage for LPC1769
    // eeprom_write_tool_offsets(tool_index);

    // For now, just display the applied offsets
    // TODO: Implement serial LCD output
    // printf("Offsets applied - X: %.3f, Y: %.3f, Z: %.3f\n",
    //        offset_x, offset_y, offset_z);
}

//! Process tool change
//! \brief Handles tool change operations including position setup
//! \param[in] tool_index Index into the tools array for the tool to select
static void process_tool_change(int tool_index) {
    // Validate tool index
    if (tool_index < 0 || tool_index >= 6) {
        // TODO: Implement error handling
        // printf("Error: Invalid tool index %d\n", tool_index);
        return;
    }

    // Update current tool
    current_tool = tool_index;

    // Apply tool offsets
    apply_tool_offsets(tool_index);

    // TODO: Implement tool changer hardware interface
    // tool_changer_select(tool_index);

    // TODO: Set spindle speed for new tool
    // spindle_set_speed(tools[tool_index].rpm);

    // TODO: Implement serial LCD update
    // printf("Tool changed to: %s\n", tools[tool_index].name);
}

//! Handle Z-probe input
//! \brief Handles Z-axis probe/touch plate detection for Z-zero setting
static void handle_z_probe(void) {
    // TODO: Implement Z-probe hardware interface for LPC1769
    // This would typically:
    // 1. Move Z-axis down slowly until contact switch activates
    // 2. Record the Z position at trigger
    // 3. Retract Z-axis
    // 4. Set Z-zero at that position
    
    // TODO: Implement serial LCD output
    // printf("Z-probe sequence started...\n");
    // printf("Moving Z-down at slow feed...\n");
    
    // Simulate probe sequence for demonstration
    // In real implementation, read physical probe switch state
    // if (probe_switch_activated()) {
    //     z_probe.z_zero_set = true;
    //     machine_z = current_z_position;
    //     printf("Z-zero set at Z = %.3f mm\n", machine_z);
    // }
    // printf("Retracting Z-axis...\n");
    
    // For now, just display status
    // printf("Z-probe: %sabled, Z-zero: %s\n",
    //        z_probe.enabled ? "en" : "dis",
    //        z_probe.z_zero_set ? "set" : "not set");
}

//! Set Z-zero position
//! \brief Sets the current Z position as machine zero (Z-zero)
//! \note This should be called after Z-probe sequence or manual adjustment
static void set_z_zero(void) {
    // Set Z-zero at current position
    machine_z = 0.0F;
    z_probe.z_zero_set = true;
    
    // TODO: Implement EEPROM storage for LPC1769
    // eeprom_write_z_zero(machine_z);
    
    // TODO: Implement serial LCD output
    // printf("Z-zero set at Z = %.3f mm\n", machine_z);
    // printf("All subsequent moves use this as Z-zero\n");
}

//! Handle UART communication with Raspberry Pi
//! \brief Manages serial communication status and Raspberry Pi detection
//! \note Runs in main loop, non-blocking
static void handle_uart_communication(void) {
    // TODO: Implement UART hardware interface for LPC1769
    // This function should:
    // 1. Check if UART data is available from Raspberry Pi
    // 2. Parse incoming component position data
    // 3. Update uart_comm.component_positions with detected SMD positions
    // 4. Update uart_comm.raspberry_present flag
    // 5. Send status updates to Raspberry Pi if needed
    
    // For now, simulate periodic Raspberry Pi detection
    // In real implementation, read UART status register and data
    
    // Simulated: Check if Raspberry Pi is responding
    // static float time_since_last_rx = 0.0f;
    // time_since_last_rx += 0.01f;  // Assuming 10ms loop iteration
    
    // if (time_since_last_rx > uart_comm.tx_timeout) {
    //     // Check UART for data
    //     // if (uart_data_available()) {
    //     //     parse_component_data(uart_read());
    //     // }
    //     // uart_comm.raspberry_present = check_raspberry_ping();
    //     // time_since_last_rx = 0.0f;
    // }
    
    // For demonstration, maintain current state
    // printf("UART: %s, Raspberry: %s, Components: %d\n",
    //        uart_comm.enabled ? "ON" : "OFF",
    //        uart_comm.raspberry_present ? "YES" : "NO",
    //        uart_comm.component_count);
}

//! Scan piece for routing
//! \brief Scans the PCB piece to determine its position and SMD component locations.
//! This uses Z-probe touch scanning at multiple points to establish accurate
//! machine coordinates and component positions relative to the board origin.
static void scan_piece_for_routing(void) {
    // TODO: Implement Z-probe scanning sequence for piece positioning
    // This function should:
    // 1. Move Z-axis to safe height above piece
    // 2. Sequentially probe multiple reference points on the PCB
    // 3. Calculate board origin and orientation based on probe results
    // 4. Detect SMD component heights/positions via Z-touch scanning
    // 5. Update machine coordinates and component positions
    // 6. Set z_probe.z_zero_set = true after successful scan
    
    // Typical scanning sequence:
    // - Probe at 4 corners of the PCB
    // - Probe at component locations
    // - Calculate transformation matrix
    // - Update machine coordinates
    
    // For demonstration, simulate a scan result
    // printf("=== Piece Scanning Started ===\n");
    // printf("Probing reference points...\n");
    
    // // Example: Probe at 4 corners
    // // float corner_positions[4][3] = {{0,0,0}, {length,0,0}, {length,width,0}, {0,width,0}};
    // // for each corner:
    // //   move Z-down slowly
    // //   wait for probe trigger
    // //   record Z position
    
    // // Calculate board origin and orientation
    // // Update machine coordinates
    
    // // Then scan component positions
    // // printf("Scanning component positions...\n");
    
    // // Set Z-zero after successful scan
    // // set_z_zero();
    
    // printf("Piece scan complete.\n");
    // printf("Board origin established.\n");
    // printf("Z-zero: %s\n", z_probe.z_zero_set ? "SET" : "NOT SET");
    
    // TODO: Implement actual Z-probe hardware interface for LPC1769
    
    // For now, just display status and offer to enable features
    // printf("Scan available via menu option 'z' if Z-probe enabled\n");
}

//! Update PnP state machine
//! \brief Advances the intelligent pick-and-place state machine
//! \note Runs in main loop, handles state transitions and component processing
//! \note Uses optimized component ordering when available
static void update_pnp_state(void) {
    // Intelligent PnP state machine management
    // This handles the sequence: IDLE -> SCANNING -> PICKING -> PLACING -> RETURN_HOME -> IDLE
    // \note Component ordering is applied when starting a new PnP sequence
    
    // State transitions based on current state and conditions
    switch (pnp_system.state) {
        case PNP_IDLE:
            // Wait for trigger or UART data from Raspberry Pi
            // If communication enabled and Raspberry has data, transition to SCANNING
            if (uart_comm.enabled && uart_comm.raspberry_present && uart_comm.component_count > 0) {
                pnp_system.state = PNP_SCANNING;
                // Optimize component order for this PnP sequence
                CNC::ComponentOrder ord = arm_controller.optimize_component_order(
                    (const NCComponent*)smd_components, uart_comm.component_count);
                pnp_system.optimized_order = ord;
                pnp_system.current_component = 0;
                // printf("PnP: Optimized order computed - total distance: %.1f mm\n", ord.total_distance);
                // printf("PnP: Transitioning to SCANNING mode - %d components detected\n", uart_comm.component_count);
            }
            // Otherwise remain in IDLE
            break;
            
        case PNP_SCANNING:
            // Perform piece scanning to establish exact positions
            // scan_piece_for_routing();
            
            // After scanning, move to first component picking
            if (true) {  // Scan complete (placeholder)
                pnp_system.state = PNP_PICKING;
                // printf("PnP: Scanning complete, moving to PICKING component %d\n", pnp_system.current_component + 1);
            }
            break;
            
        case PNP_PICKING:
            // Intelligent picking logic:
            // - Move to component position (X, Y from UART data or optimized order)
            // - Lower Z to pick height
            // - Activate vacuum/gripper
            // - Verify component pickup
            // - Raise Z to safe height
            // - Transition to PLACING
            
            // Use optimized component order if available
            // Apply nearest-neighbor reordering when picking next component
            if (pnp_system.optimized_order.count > 0 && 
                pnp_system.current_component < pnp_system.optimized_order.count) {
                // Component order already applied when transitioning from IDLE
                // The optimized order was computed and stored in pnp_system.optimized_order
            }
            
            // For demonstration, advance after short delay
            // if (pick_complete) {
            pnp_system.state = PNP_PLACING;
            // printf("PnP: Component %d picked, transitioning to PLACING\n", pnp_system.current_component + 1);
            //}
            break;
            
        case PNP_PLACING:
            // Intelligent placing logic:
            // - Move to placement position on PCB
            // - Lower Z to place height
            // - Deactivate vacuum/gripper
            // - Verify component placement
            // - Raise Z to safe height
            // - Mark component as placed
            // - Move to next component or return home
            
            // Mark current component as placed
            if (pnp_system.current_component >= 0 && pnp_system.current_component < 10) {
                // smd_components[pnp_system.current_component].placed = true;
            }
            
            // Move to next component using optimized order
            pnp_system.current_component++;
            if (pnp_system.current_component >= uart_comm.component_count && uart_comm.component_count > 0) {
                // All components placed, return home
                pnp_system.state = PNP_RETURN_HOME;
                // printf("PnP: All components placed, returning home\n");
            } else if (uart_comm.component_count > 0) {
                // Pick next component
                pnp_system.state = PNP_PICKING;
                // printf("PnP: Picking next component %d\n", pnp_system.current_component + 1);
            } else {
                // No more components, return home
                pnp_system.state = PNP_RETURN_HOME;
            }
            break;
            
        case PNP_RETURN_HOME:
            // Return to home position, reset to IDLE
            pnp_system.state = PNP_IDLE;
            // Cleanup optimized order
            if (pnp_system.optimized_order.new_order) {
                delete[] pnp_system.optimized_order.new_order;
                pnp_system.optimized_order.new_order = nullptr;
                pnp_system.optimized_order.count = 0;
                pnp_system.optimized_order.total_distance = 0.0F;
            }
            // printf("PnP: Returned to home position\n");
            break;
            
        case PNP_ERROR:
            // Error handling: stop motors, signal error, wait for reset
            // printf("PnP: Error state - check hardware\n");
            // pnp_system.state = PNP_IDLE;  // Auto-recover or wait for manual reset
            break;
    }
}

//! Intelligent pick-and-place operation
//! \brief Executes the PnP sequence for current component based on state and positions
//! \note Uses UART data for component positions if communication enabled,
//! otherwise uses pre-configured SMD component positions
//! \note Supports dual-head PnP mode when dual_pnp.enabled is true
static void intelligent_pick_place(void) {
    // Intelligent pick-and-place execution
    // This is the core function that coordinates X, Y, Z movement with
    // smart decision-making based on communication status and component data
    
    // Check if we have valid component positions
    bool has_positions = false;
    float target_x = 0.0f, target_y = 0.0f, target_z = 0.0f;
    
    if (uart_comm.enabled && uart_comm.raspberry_present && uart_comm.component_count > 0) {
        // Use UART-detected component positions
        has_positions = true;
        if (pnp_system.current_component < uart_comm.component_count) {
            target_x = uart_comm.component_positions[pnp_system.current_component][0];
            target_y = uart_comm.component_positions[pnp_system.current_component][1];
            target_z = uart_comm.component_positions[pnp_system.current_component][2];
            // printf("PnP: Using UART position %d: X=%.2f, Y=%.2f, Z=%.2f\n",
            //        pnp_system.current_component + 1, target_x, target_y, target_z);
        }
    } else if (pnp_system.current_component < 10) {
        // Use pre-configured SMD component positions
        has_positions = true;
        target_x = smd_components[pnp_system.current_component].position[0];
        target_y = smd_components[pnp_system.current_component].position[1];
        target_z = smd_components[pnp_system.current_component].position[2];
        // printf("PnP: Using configured position %d: X=%.2f, Y=%.2f, Z=%.2f\n",
        //        pnp_system.current_component + 1, target_x, target_y, target_z);
    }
    
    if (has_positions) {
        // Determine which head to use based on dual-PnP mode and component index
        int target_head = 0;  // Default to head A
        
        if (dual_pnp.enabled) {
            // Alternate heads or use specific head based on component
            // Simple alternation: even components -> head A, odd -> head B
            if (pnp_system.current_component % 2 == 0) {
                target_head = 0;  // Head A
            } else {
                target_head = 1;  // Head B
            }
            // printf("PnP: Dual-head mode - using Head %d for component %d\n", target_head + 1, pnp_system.current_component + 1);
        }
        
        // Apply head offset if in dual-head mode
        float head_offset_x = 0.0f;
        if (dual_pnp.enabled && target_head == 1) {
            // Use the spacing configuration for head B offset
            head_offset_x = dual_pnp.spacing;
            // printf("PnP: Applying head offset of %.1f mm for Head B\n", dual_pnp.spacing);
        }
        
        // Adjust target position based on active head
        float adjusted_x = target_x + head_offset_x;
        float adjusted_y = target_y;
        float adjusted_z = target_z;
        
        // TODO: Implement actual arm controller movement
        // Example movement sequence:
        // 1. Move X,Y to component position at safe Z height
        // if (target_head == 0) {
        //     arm_controller.move_to_xy(adjusted_x, adjusted_y, pnp_system.pick_height);
        // } else {
        //     arm_controller.move_to_xy(adjusted_x, adjusted_y, pnp_system.pick_height);
        // }
        // 
        // 2. Lower Z to pick height
        // arm_controller.move_to_z(target_z + pnp_system.pick_height);
        // 
        // 3. Activate pickup mechanism (vacuum/gripper)
        // arm_controller.pick_component();
        // 
        // 4. Raise Z to safe height
        // arm_controller.move_to_z(pnp_system.pick_height);
        // 
        // 5. Move to placement position
        // if (target_head == 0) {
        //     arm_controller.move_to_xy(placement_x, placement_y);
        // } else {
        //     // For head B, adjust placement position
        //     arm_controller.move_to_xy(placement_x + dual_pnp.spacing, placement_y);
        // }
        // 
        // 6. Lower Z to place height
        // arm_controller.move_to_z(place_height);
        // 
        // 7. Deactivate pickup mechanism
        // arm_controller.place_component();
        // 
        // 8. Return to home or next position
        // printf("PnP: Picking and placing component %d at (%.2f, %.2f, %.2f) with Head %d\n",
        //        pnp_system.current_component + 1, adjusted_x, adjusted_y, adjusted_z, target_head + 1);
    }
}

//! Handle dual PnP menu
//! \brief Handles dual-head configuration and camera integration options
static void handle_dual_pnp_menu(void) {
    int choice;

    // TODO: Implement serial input reading for LPC1769
    // For demonstration, show menu options

    // Display current dual-PnP configuration
    // printf("=== Dual PnP Configuration ===\n");
    // printf("Dual-head mode: %s\n", dual_pnp.enabled ? "ENABLED" : "DISABLED");
    // printf("Active head: %s (Head %d)\n", 
    //        dual_pnp.active_head == 0 ? "Head A" : "Head B", dual_pnp.active_head + 1);
    // if (dual_pnp.enabled) {
    //     printf("Head A position - X: %.2f, Y: %.2f, Z: %.2f\n",
    //            dual_pnp.head_a_position[0], dual_pnp.head_a_position[1], dual_pnp.head_a_position[2]);
    //     printf("Head B position - X: %.2f, Y: %.2f, Z: %.2f\n",
    //            dual_pnp.head_b_position[0], dual_pnp.head_b_position[1], dual_pnp.head_b_position[2]);
    //     printf("Head spacing: %.1f mm\n", dual_pnp.spacing);
    // }

    // printf("\n=== Dual PnP Menu ===\n");
    // printf("1. Toggle Dual-head mode ON/OFF\n");
    // printf("2. Select Active Head (A/B)\n");
    // printf("3. Adjust Head Spacing\n");
    // printf("4. Camera Integration\n");
    // printf("5. Return to main menu\n");
    // printf("Enter choice: ");
    // scanf("%d", &choice);

    // switch (choice) {
    //     case 1:
    //         toggle_dual_pnp();
    //         break;
    //     case 2:
    //         // Select active head
    //         dual_pnp.active_head = (dual_pnp.active_head == 0) ? 1 : 0;
    //         // printf("Active head switched to %s\n", 
    //         //        dual_pnp.active_head == 0 ? "Head A" : "Head B");
    //         break;
    //     case 3:
    //         // Adjust head spacing
    //         // printf("Enter new spacing (current: %.1f mm): ", dual_pnp.spacing);
    //         // scanf("%f", &dual_pnp.spacing);
    //         // printf("Head spacing set to %.1f mm\n", dual_pnp.spacing);
    //         break;
    //     case 4:
    //         // Camera integration toggle
    //         // TODO: Implement camera integration
    //         // printf("Camera integration toggled: %s\n", camera_enabled ? "ON" : "OFF");
    //         break;
    //     case 5:
    //         // Return to main menu
    //         show_main_menu();
    //         break;
    //     default:
    //         // printf("Invalid choice\n");
    //         break;
    // }
}

//! Toggle dual PnP mode
//! \brief Enables/disables the dual-head pick-and-place mode
static void toggle_dual_pnp(void) {
    dual_pnp.enabled = !dual_pnp.enabled;
    // printf("Dual-head mode %s\n", dual_pnp.enabled ? "ENABLED" : "DISABLED");
    if (!dual_pnp.enabled) {
        // Reset head positions when disabling
        dual_pnp.head_a_position[0] = 0.0f;
        dual_pnp.head_a_position[1] = 0.0f;
        dual_pnp.head_a_position[2] = 0.0f;
        dual_pnp.head_b_position[0] = dual_pnp.spacing;
        dual_pnp.head_b_position[1] = 0.0f;
        dual_pnp.head_b_position[2] = 0.0f;
        // printf("Head positions reset to defaults\n");
    }
}

//! Handle menu input
//! \brief Processes menu selection input from serial console
//! \param input The character input from the user
static void handle_menu_input(char input) {
    switch (input) {
        case '1':
            // Select tool 1
            // TODO: Implement
            // printf("Seleccionado: %s\n", tools[0].name);
            break;

        case '2':
            // Select tool 2
            // TODO: Implement
            // current_tool = 1;
            // apply_tool_offsets(current_tool);
            // printf("Seleccionado: %s\n", tools[1].name);
            break;

        case '3':
            // Select tool 3
            // TODO: Implement
            // current_tool = 2;
            // apply_tool_offsets(current_tool);
            // printf("Seleccionado: %s\n", tools[2].name);
            break;

        case '4':
            // Select tool 4
            // TODO: Implement
            // current_tool = 3;
            // apply_tool_offsets(current_tool);
            // printf("Seleccionado: %s\n", tools[3].name);
            break;

        case '5':
            // Select tool 5
            // TODO: Implement
            // current_tool = 4;
            // apply_tool_offsets(current_tool);
            // printf("Seleccionado: %s\n", tools[4].name);
            break;

        case '6':
            // Select tool 6
            // TODO: Implement
            // current_tool = 5;
            // apply_tool_offsets(current_tool);
            // printf("Seleccionado: %s\n", tools[5].name);
            break;

        case 'c':
            // Calculate offsets for current tool
            // TODO: Implement
            // calculate_axis_offsets(&machine_x, &machine_y, &machine_z, current_tool);
            // printf("Offsets calculados para: %s\n", tools[current_tool].name);
            break;

        case 'p':
            // Print current position
            // TODO: Implement
            // printf("Posicion actual - X: %.3f, Y: %.3f, Z: %.3f\n",
            //        machine_x, machine_y, machine_z);
            break;

        case 'z':
            // Z-axis adjustment menu
            // TODO: Implement Z-probe sequence
            // printf("=== Z-axis Adjustment Menu ===\n");
            // printf("1. Set Z-zero (probe)\n");
            // printf("2. Adjust Z offset\n");
            // printf("3. Scan piece for routing\n");
            // printf("4. Return to main menu\n");
            break;

        case 'P':
            // PnP intelligent menu
            // TODO: Implement PnP control
            // printf("=== Intelligent PnP Menu ===\n");
            // printf("1. Start PnP sequence\n");
            // printf("2. Stop PnP\n");
            // printf("3. Return to main menu\n");
            break;

        case 'u':
            // UART communication toggle
            // Toggle UART communication with Raspberry Pi
            uart_comm.enabled = !uart_comm.enabled;
            // printf("UART communication %s\n", uart_comm.enabled ? "ENABLED" : "DISABLED");
            if (!uart_comm.enabled) {
                // Reset communication state when disabling
                uart_comm.raspberry_present = false;
                uart_comm.component_count = 0;
                // printf("UART state reset\n");
            }
            break;

        case 'd':
            // Dual PnP toggle
            // Toggle dual-head pick-and-place mode
            toggle_dual_pnp();
            // printf("Dual-head mode %s\n", dual_pnp.enabled ? "ENABLED" : "DISABLED");
            break;

case 'C':
            // Camera integration toggle
            // TODO: Implement camera integration
            // printf("Camera integration toggled\n");
            // In a real implementation, this would:
            // - Enable camera capture from connected camera module
            // - Display component positions on camera feed
            // - Allow position adjustment via camera overlay
            // - Save calibrated positions for PnP operations
            // printf("Camera mode: %s (under development)\n", camera_enabled ? "ACTIVE" : "INACTIVE");

        case 'h':
            // Show help
            // TODO: Implement
            // printf("Ayuda: use 1-6 para seleccionar herramienta\n");
            // printf("z = ajustes Z, pnp = PnP inteligente, u = UART/Raspberry, d = dual PnP, cmera = camera\n");
            break;

        case 'm':
            // Show main menu
            show_main_menu();
            break;

        case 'r':
            // Reset/Restart menu
            // TODO: Implement system reset
            // printf("Reiniciando sistema...\n");
            // printf("UART: %s\n", uart_comm.enabled ? "ON" : "OFF");
            // printf("PnP state: %s\n", (int)pnp_system.state);
            // printf("Dual PnP: %s\n", dual_pnp.enabled ? "ENABLED" : "DISABLED");
            break;

        case 's':
            // Scan piece for routing
            scan_piece_for_routing();
            break;

        default:
            // TODO: Implement unknown input handling
            // printf("Opcion no reconocida. use h para ayuda\n");
            break;
    }
}

//! Entry point for menu system from interrupt or task
//! \brief Called from serial ISR or FreeRTOS task to process menu input
//! \param input Character received from serial console
void menu_process_input(char input) {
    handle_menu_input(input);
}