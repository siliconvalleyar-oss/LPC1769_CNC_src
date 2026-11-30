#include "nc_parser.h"
#include <cstring>
#include <cstdio>
#include <cctype>

// Use C library absolute value for float
#define ABS_F(x) ((x) < 0 ? -(x) : (x))

// Simple integer parser for environments without atoi
static int parse_int(const char* str) {
    int result = 0;
    int sign = 1;
    if (*str == '-') {
        sign = -1;
        str++;
    }
    while (*str >= '0' && *str <= '9') {
        result = result * 10 + (*str - '0');
        str++;
    }
    return result * sign;
}

// Simple float parser for environments without atof
static float parse_float(const char* str) {
    float result = 0.0F;
    float divisor = 1.0F;
    int sign = 1;
    if (*str == '-') {
        sign = -1;
        str++;
    }
    while (*str >= '0' && *str <= '9') {
        result = result * 10.0F + (*str - '0');
        str++;
    }
    if (*str == '.') {
        str++;
        float place = 0.1F;
        while (*str >= '0' && *str <= '9') {
            result += (*str - '0') * place;
            place *= 0.1F;
            str++;
        }
    }
    return result * sign / divisor;
}

namespace CNC {

NCParser::NCParser() : data_{} {
    data_.metric = true;
    data_.feed_rate_multiplier = 1000.0F;
    data_.gcode_line_count = 0;
    data_.component_count = 0;
    data_.move_count = 0;
    // Inicializar tipos de G-code contados
    for(int i=0; i<GCODE_TYPE_MAX; i++) {
        data_.gcode_type_count[i] = 0;
    }
}

NCParser::~NCParser() {}

bool NCParser::parse_file(const char* content) {
    if (content == nullptr) return false;

    data_ = {};
    data_.metric = true;
    data_.feed_rate_multiplier = 1000.0F;
    data_.gcode_line_count = 0;
    data_.component_count = 0;
    data_.move_count = 0;
    // Inicializar tipos de G-code contados
    for(int i=0; i<GCODE_TYPE_MAX; i++) {
        data_.gcode_type_count[i] = 0;
    }

    char line[256];
    int line_len = 0;

    while (*content) {
        // Extract one line (up to newline or end)
        line_len = 0;
        while (*content && *content != '\n' && *content != '\r' && line_len < 255) {
            line[line_len] = *content;
            content++;
            line_len++;
        }
        line[line_len] = '\0';

        // Skip CR
        if (*content == '\r') content++;
        // Skip LF
        if (*content == '\n') content++;

        // Skip empty lines and comments
        if (line[0] == '\0' || line[0] == ';') continue;

        parse_line(line);
    }

    return data_.gcode_line_count > 0;
}

void NCParser::parse_line(const char* line) {
    data_.gcode_line_count++;

    // Check for unit specification (G21=metric, G20=inch)
    if (strstr(line, "G21") != nullptr) {
        data_.metric = true;
    }
    if (strstr(line, "G20") != nullptr) {
        data_.metric = false;
    }

    // Parse coordinates: X, Y, Z, E, F
    float x=0, y=0, z=0, e=0, f=0;
    extract_coords(line, x, y, z, e, f);

    // Track moves (if any axis has significant movement)
    if (ABS_F(x) > 0.001F || ABS_F(y) > 0.001F || ABS_F(z) > 0.001F) {
        if (data_.move_count < MAX_PARSED_MOVES) {
            data_.moves[data_.move_count].x = x;
            data_.moves[data_.move_count].y = y;
            data_.moves[data_.move_count].z = z;
            data_.moves[data_.move_count].e = e;
            data_.moves[data_.move_count].feed_rate = f;
            data_.move_count++;
        }
    }

    // Track component placement
    NCComponent comp;
    if (is_placement_command(line, comp)) {
        // Increment component count (components stored externally via get_components)
        if (data_.component_count < MAX_PARSED_COMPONENTS) {
            data_.component_count++;
        }
    }

    // Classify and count G-code type
    auto gtype = classify_gcode(line);
    if (gtype >= GCODE_TYPE_LINEAR && gtype < GCODE_TYPE_MAX) {
        data_.gcode_type_count[gtype]++;
    }
}

bool NCParser::extract_coords(const char* line, float& x, float& y, float& z, float& e, float& f) {
    // Look for X, Y, Z, E, F parameters
    // Format: G1 X10 Y20 F1000 or similar

    x = 0; y = 0; z = 0; e = 0; f = 0;

    // Parse X, Y values using parse_float
    // Find X in line
    const char* p = line;
    // Simple parsing: look for X<value> pattern
    // Skip to find X
    while (*p && *p != 'X') p++;

    if (*p == 'X') {
        p++; // skip X
        x = parse_float(p);
        // After X value, look for Y
        // Simple: find next number
        char buf[16] = {0};
        int i = 0;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r' && i < 15) {
            buf[i] = *p;
            p++;
            i++;
        }
        buf[i] = '\0';
        y = parse_float(buf);
    }

    // Z, E, F are set to 0 by default for simplified parsing
    // A line with any axis movement is considered a move
    return (ABS_F(x) > 0.001F || ABS_F(y) > 0.001F);
}

bool NCParser::is_placement_command(const char* line, NCComponent& comp) {
    // Component placement commands typically use G code with X,Y coordinates

    // Look for X and Y coordinates (required for placement)
    float x=0, y=0;
    bool has_x = (strchr(line, 'X') != nullptr);
    bool has_y = (strchr(line, 'Y') != nullptr);

    if (!has_x || !has_y) return false;

    // Extract reference designator if present (e.g., R1, R2, C10)
    comp.reference[0] = '\0';
    const char* ref_pos = strchr(line, 'R');
    if (ref_pos != nullptr) {
        ref_pos++; // skip R
        // Copy until space/newline
        int i = 0;
        while (ref_pos[i] && ref_pos[i] != ' ' && ref_pos[i] != '\t' &&
               ref_pos[i] != '\n' && ref_pos[i] != '\r' && i < 15) {
            comp.reference[i] = ref_pos[i];
            i++;
        }
        comp.reference[i] = '\0';
    }

    // Extract side (Top/Bottom)
    comp.side[0] = '\0';
    if (strstr(line, "T0") != nullptr) {
        strcpy(comp.side, "top");
    } else if (strstr(line, "T1") != nullptr) {
        strcpy(comp.side, "bottom");
    }

    // Extract rotation (S parameter)
    comp.rotation[0] = '\0';
    size_t s_pos = strcspn(line, "S");
    if (s_pos < strlen(line)) {
        const char* val_start = line + s_pos + 1;
        char val_str[16] = {0};
        int i = 0;
        while (val_start[i] && val_start[i] != ' ' && val_start[i] != '\t' &&
               val_start[i] != '\n' && val_start[i] != '\r' && i < 15) {
            val_str[i] = val_start[i];
            i++;
        }
        val_str[i] = '\0';
        int val = parse_int(val_str);
        if (val != 0) {
            snprintf(comp.rotation, sizeof(comp.rotation), "%d degrees", val);
        }
    }

    // Extract X,Y positions using parse_float
    x = parse_float(line);
    // Simple Y extraction - find after X
    const char* after_x = strchr(line, 'X');
    if (after_x) {
        after_x++; // skip X
        // Get number after X (stop at space)
        char y_buf[16] = {0};
        int j = 0;
        while (*(after_x + 1 + j) && *(after_x + 1 + j) != ' ' && j < 15) {
            y_buf[j] = *(after_x + 1 + j);
            j++;
        }
        y_buf[j] = '\0';
        y = parse_float(y_buf);
    }

    comp.position[0] = x;
    comp.position[1] = y;
    comp.position[2] = 0.0F;

    // A valid placement command must have meaningful X,Y coordinates
    // or a reference designator
    bool has_meaningful_pos = (ABS_F(x) > 0.001F || ABS_F(y) > 0.001F);
    bool has_ref = (comp.reference[0] != '\0');

    return has_meaningful_pos || has_ref;
}

void NCParser::parse_rotation(const char* line, char* rotation_out, int max_len) {
    // Look for rotation specifications Snnn or Rnnn
    // Using C-style string functions

    // Clear output
    rotation_out[0] = '\0';

    // Look for S parameter
    size_t s_pos = strcspn(line, "S");
    if (s_pos < strlen(line)) {
        const char* val_start = line + s_pos + 1;
        char val_str[16] = {0};
        int i = 0;
        while (val_start[i] && val_start[i] != ' ' && val_start[i] != '\t' &&
               val_start[i] != '\n' && val_start[i] != '\r' && i < 15) {
            val_str[i] = val_start[i];
            i++;
        }
        val_str[i] = '\0';
        int val = parse_int(val_str);
        if (val != 0) {
            snprintf(rotation_out, max_len, "%d degrees", val);
        }
    }

    // Look for R parameter
    size_t r_pos = strcspn(line, "R");
    if (r_pos < strlen(line)) {
        const char* val_start = line + r_pos + 1;
        char val_str[16] = {0};
        int i = 0;
        while (val_start[i] && val_start[i] != ' ' && val_start[i] != '\t' &&
               val_start[i] != '\n' && val_start[i] != '\r' && i < 15) {
            val_str[i] = val_start[i];
            i++;
        }
        val_str[i] = '\0';
        int val = parse_int(val_str);
        if (val != 0) {
            snprintf(rotation_out, max_len, "%d degrees", val);
        }
    }

    if (rotation_out[0] == '\0') {
        snprintf(rotation_out, max_len, "0 degrees");
    }
}

NCParser::GCodeType NCParser::classify_gcode(const char* line) {
    // Simple G-code classification
    if (line == nullptr || line[0] != 'G') return NONE;

    // Extract the G code number after 'G'
    const char* g_pos = strchr(line, 'G');
    if (g_pos == nullptr) return NONE;

    g_pos++; // skip G
    // Find the number (consecutive digits)
    char num_buf[16] = {0};
    int i = 0;
    while (g_pos[i] >= '0' && g_pos[i] <= '9' && i < 15) {
        num_buf[i] = g_pos[i];
        i++;
    }
    num_buf[i] = '\0';

    if (num_buf[0] == '\0') return NONE;

    int gcode = parse_int(num_buf);

    switch (gcode) {
        case 0:  return LINEAR;   // G0 - rapid positioning
        case 1:  return LINEAR;   // G1 - linear interpolation
        case 2:  return ARC;      // G2 - clockwise arc
        case 3:  return ARC;      // G3 - counterclockwise arc
        case 4:  return DWELL;    // G4 - dwell
        case 10: return PLACEMENT; // G10 - WCS offset setting
        case 17: return LINEAR;   // G17 - XY plane
        case 18: return LINEAR;   // G18 - XZ plane
        case 19: return LINEAR;   // G19 - YZ plane
        case 20: return METRIC;   // G21 - metric units
        case 21: return ABSOLUTE; // G90 - absolute positioning
        case 28: return HOME;     // G28 - home
        case 30: return ENDFILE;  // G30/M30 - end of program
        case 33: return PROBE;    // G33 - slope sensor
        case 34: return PROBE;    // G34 - taper probe
        case 38: return PROBE;    // G38 - probing
        case 80: return DRILL;    // G80 - can cycle cancel
        case 81: return DRILL;    // G81 - drilling cycle (first hole)
        case 82: return DRILL;    // G82 - drilling with countersink
        case 83: return DRILL;    // G83 - deep hole drilling
        case 84: return TAPPING;  // G84 - tapping cycle
        case 90: return ABSOLUTE; // G90 - absolute positioning
        case 91: return RELATIVE; // G91 - relative positioning
        case 92: return OFFSET;   // G92 - set coordinate system
        case 93: return FEEDRATE; // G93 - feed rate mode (inverse time)
        case 94: return FEEDMM;   // G94 - feed rate mm/min
        case 98: return RETURN;   // G98 - return to level plane
        default: return NONE;
    }
}

} // namespace CNC