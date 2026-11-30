#ifndef NC_PARSER_H
#define NC_PARSER_H

#include <cstdint>
#include <cstring>
#include <cstdio>

// Helper: absolute value for float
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
    return result * sign;
}

// Enumeración de tipos de G-code
enum GCodeType {
    NONE = 0,
    LINEAR,      // G0, G1 - lineal
    ARC,         // G2, G3 - arco circular
    DWELL,       // G4 - retardo
    PLACEMENT,   // G10 - offset WCS
    HOME,        // G28 - homing
    METRIC,      // G21 - metric units
    ABSOLUTE,    // G90 - modo absoluto
    RELATIVE,    // G91 - modo relativo
    OFFSET,      // G92 - establecer coordenadas
    FEEDRATE,    // G93 - feed rate inverso
    FEEDMM,      // G94 - feed rate mm/min
    PROBE,       // G33, G34, G38 - probe
    DRILL,       // G80-G84 - ciclos de taladro
    RETURN,      // G98 - retorno al plano original
    TAPPING,     // G84 - roscado
    ABSOLUTE_VAL,// alias para ABSOLUTE
    RELATIVE_VAL // alias para RELATIVE
};

// Maximum counts for parsed data
#define MAX_PARSED_MOVES 100
#define MAX_PARSED_COMPONENTS 100

// Convenience constants for GCode type indices
enum GCodeTypeIndex {
    GCI_LINEAR = 0,
    GCI_ARC,
    GCI_DWELL,
    GCI_PLACEMENT,
    GCI_HOME,
    GCI_METRIC,
    GCI_ABSOLUTE,
    GCI_RELATIVE,
    GCI_OFFSET,
    GCI_FEEDRATE,
    GCI_FEEDMM,
    GCI_RETURN,
    GCI_TYPE_MAX
};

// Punto de movimiento parsed
struct NCPoint {
    float x;
    float y;
    float z;
    float e;
    float feed_rate;
};

// Componente parsed para pick-and-place
struct NCComponent {
    char reference[16];     // Designador (R1, R2, C10, etc.)
    float position[3];      // x, y, z en mm
    char side[8];           // "top" o "bottom"
    char rotation[32];      // ej. "45 degrees"
};

// Datos parsed completos
struct NCFileData {
    int gcode_line_count;
    int component_count;
    int move_count;
    bool metric;
    float feed_rate_multiplier;
    // Conteos por tipo de G-code
    int gcode_type_count[20]; // GCODE_TYPE_LINEAR through GCODE_TYPE_RETURN
    // Puntos de movimiento parsed (máximo MAX_PARSED_MOVES)
    NCPoint moves[MAX_PARSED_MOVES];
};

// Classificador NCParser - todas las implementaciones son inline
class NCParser {
public:
    NCParser();
    ~NCParser();

    // Parse NC/ G-code file content (C-style string)
    bool parse_file(const char* content) {
        if (content == nullptr) return false;

        data_ = NCFileData{};
        data_.metric = true;
        data_.feed_rate_multiplier = 1000.0F;
        data_.gcode_line_count = 0;
        data_.component_count = 0;
        data_.move_count = 0;
        for (int i = 0; i < GCI_TYPE_MAX; i++) {
            data_.gcode_type_count[i] = 0;
        }

        char line[256];
        int line_len = 0;

        while (*content) {
            line_len = 0;
            while (*content && *content != '\n' && *content != '\r' && line_len < 255) {
                line[line_len] = *content;
                content++;
                line_len++;
            }
            line[line_len] = '\0';

            if (*content == '\r') content++;
            if (*content == '\n') content++;

            if (line[0] == '\0' || line[0] == ';') continue;

            parse_line(line);
        }

        return data_.gcode_line_count > 0;
    }

    // Get parsed data
    const NCFileData& get_data() const { return data_; }

    // Extract component positions (for pick-and-place)
    // Fills components array, returns number actually filled
    int get_components(NCComponent* components, int max_components) const {
        int count = 0;
        for (int i = 0; i < data_.move_count && count < max_components; i++) {
            if (data_.gcode_type_count[GCI_PLACEMENT] > 0 && count < max_components) {
                NCComponent comp;
                comp.position[0] = data_.moves[i].x;
                comp.position[1] = data_.moves[i].y;
                comp.position[2] = data_.moves[i].z;
                comp.side[0] = '\0';
                comp.rotation[0] = '\0';
                comp.reference[0] = '\0';
                components[count++] = comp;
            }
        }
        return count;
    }

    // Extract movement points
    // Fills moves array, returns number actually filled
    int get_moves(NCPoint* moves, int max_moves) const {
        int count = 0;
        for (int i = 0; i < data_.move_count && count < max_moves; i++) {
            moves[i].x = data_.moves[i].x;
            moves[i].y = data_.moves[i].y;
            moves[i].z = data_.moves[i].z;
            moves[i].e = data_.moves[i].e;
            moves[i].feed_rate = data_.moves[i].feed_rate;
            count++;
        }
        return count;
    }

    // Check if file uses metric units
    bool is_metric() const { return data_.metric; }

    // Get default feed rate multiplier
    float get_feed_rate() const { return data_.feed_rate_multiplier; }

    // Get count of a specific G-code type
    int get_gcode_count(GCodeType type) const {
        int idx = static_cast<int>(type);
        if (idx >= 0 && idx < GCI_TYPE_MAX) {
            return data_.gcode_type_count[idx];
        }
        return 0;
    }

    // Get human-readable name for GCodeType
    const char* gcode_name(GCodeType type) {
        switch (type) {
            case NONE: return "NONE";
            case LINEAR: return "LINEAR";
            case ARC: return "ARC";
            case DWELL: return "DWELL";
            case PLACEMENT: return "PLACEMENT";
            case HOME: return "HOME";
            case METRIC: return "METRIC";
            case ABSOLUTE: return "ABSOLUTE";
            case RELATIVE: return "RELATIVE";
            case OFFSET: return "OFFSET";
            case FEEDRATE: return "FEEDRATE";
            case FEEDMM: return "FEEDMM";
            case PROBE: return "PROBE";
            case DRILL: return "DRILL";
            case RETURN: return "RETURN";
            case TAPPING: return "TAPPING";
            case ABSOLUTE_VAL: return "ABSOLUTE_VAL";
            case RELATIVE_VAL: return "RELATIVE_VAL";
            default: return "UNKNOWN";
        }
    }

    // Get parsed position for a specific move
    bool get_move_position(int index, float& x, float& y, float& z) const {
        if (index >= 0 && index < data_.move_count) {
            x = data_.moves[index].x;
            y = data_.moves[index].y;
            z = data_.moves[index].z;
            return true;
        }
        x = y = z = 0.0F;
        return false;
    }

    // Get feed rate for a specific move
    float get_move_feed_rate(int index) const {
        if (index >= 0 && index < data_.move_count) {
            return data_.moves[index].feed_rate;
        }
        return 0.0F;
    }

    // Parse a line and extract G-code type and coordinates
    void parse_and_classify(const char* line, NCComponent& comp, float& x, float& y, float& z, float& feed_rate) {
        data_.gcode_line_count++;

        // Check for unit specification
        if (strstr(line, "G21") != nullptr) data_.metric = true;
        if (strstr(line, "G20") != nullptr) data_.metric = false;

        // Parse coordinates
        float e_val = 0.0F, f_val = 0.0F;
        extract_coords(line, x, y, z, e_val, f_val);

        // Track moves
        if (ABS_F(x) > 0.001F || ABS_F(y) > 0.001F || ABS_F(z) > 0.001F) {
            if (data_.move_count < MAX_PARSED_MOVES) {
                data_.moves[data_.move_count].x = x;
                data_.moves[data_.move_count].y = y;
                data_.moves[data_.move_count].z = z;
                data_.moves[data_.move_count].e = 0.0F;
                data_.moves[data_.move_count].feed_rate = 0.0F;
                data_.move_count++;
            }
        }

        // Track component placement
        float cx=0, cy=0;
        if (is_placement_command(line, comp, cx, cy)) {
            if (data_.component_count < MAX_PARSED_COMPONENTS) {
                data_.component_count++;
            }
        }

        // Classify G-code type
        int gtype = classify_gcode(line);
        if (gtype >= 0 && gtype < GCI_TYPE_MAX) {
            data_.gcode_type_count[gtype]++;
        }
    }

    // Extract WCS offsets from G10/G92 commands
    bool extract_wcs_offsets(const char* line, float& x, float& y, float& z) {
        x = 0; y = 0; z = 0;

        if (strstr(line, "G10") != nullptr) {
            const char* p = line;
            p += 3;
            while (*p && (*p == ' ' || *p == '\t')) p++;
            if (*p == 'L' || *p == 'l') {
                p++;
                while (*p && (*p == ' ' || *p == '\t')) p++;
                if (*p == 'P' || *p == 'p') {
                    p++;
                    while (*p && (*p == ' ' || *p == '\t')) p++;
                }
            }
            float vals[3] = {0, 0, 0};
            int idx = 0;
            while (*p && idx < 3) {
                while (*p && (*p == 'X' || *p == 'x')) p++;
                if (*p >= '0' && *p <= '9') {
                    vals[idx] = parse_float(p);
                    idx++;
                } else {
                    break;
                }
            }
            x = vals[0];
            y = vals[1];
            z = vals[2];
        }
        return (ABS_F(x) > 0.001F || ABS_F(y) > 0.001F || ABS_F(z) > 0.001F);
    }

    // Parse a single G-code line (C-style)
    void parse_line(const char* line) {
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

        // Find X in line
        const char* p = line;
        while (*p && *p != 'X') p++;

        if (*p == 'X') {
            p++;
            x = parse_float(p);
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

        // Z, E, F are set to 0 by default
    }

    // Extract X,Y,Z,E,F values from a line
    bool extract_coords(const char* line, float& x, float& y, float& z, float& e, float& f) {
        x = 0; y = 0; z = 0; e = 0; f = 0;

        // Find X in line
        const char* p = line;
        while (*p && *p != 'X') p++;

        if (*p == 'X') {
            p++;
            x = parse_float(p);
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

        // Z, E, F are set to 0 by default
        return (ABS_F(x) > 0.001F || ABS_F(y) > 0.001F);
    }

    // Determine if line is a component placement command
    bool is_placement_command(const char* line, NCComponent& comp, float& out_x, float& out_y) {
        bool has_x = (strchr(line, 'X') != nullptr);
        bool has_y = (strchr(line, 'Y') != nullptr);

        if (!has_x || !has_y) return false;

        comp.reference[0] = '\0';
        const char* ref_pos = strchr(line, 'R');
        if (ref_pos != nullptr) {
            ref_pos++;
            int i = 0;
            while (ref_pos[i] && ref_pos[i] != ' ' && ref_pos[i] != '\t' &&
                   ref_pos[i] != '\n' && ref_pos[i] != '\r' && i < 15) {
                comp.reference[i] = ref_pos[i];
                i++;
            }
            comp.reference[i] = '\0';
        }

        comp.side[0] = '\0';
        if (strstr(line, "T0") != nullptr) {
            strcpy(comp.side, "top");
        } else if (strstr(line, "T1") != nullptr) {
            strcpy(comp.side, "bottom");
        }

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

        out_x = parse_float(line);
        const char* after_x = strchr(line, 'X');
        if (after_x) {
            after_x++;
            char y_buf[16] = {0};
            int j = 0;
            while (*(after_x + 1 + j) && *(after_x + 1 + j) != ' ' && j < 15) {
                y_buf[j] = *(after_x + 1 + j);
                j++;
            }
            y_buf[j] = '\0';
            out_y = parse_float(y_buf);
        }

        comp.position[0] = out_x;
        comp.position[1] = out_y;
        comp.position[2] = 0.0F;

        bool has_meaningful_pos = (ABS_F(out_x) > 0.001F || ABS_F(out_y) > 0.001F);
        bool has_ref = (comp.reference[0] != '\0');

        return has_meaningful_pos || has_ref;
    }

    // Classify G-code type
    GCodeType classify_gcode(const char* line) {
        int gcode_num = 0;
        const char* g_pos = strchr(line, 'G');
        if (g_pos != nullptr) {
            g_pos++;
            char num_buf[16] = {0};
            int i = 0;
            while (*g_pos >= '0' && *g_pos <= '9' && i < 15) {
                num_buf[i] = *g_pos;
                i++;
                g_pos++;
            }
            num_buf[i] = '\0';
            if (num_buf[0] != '\0') {
                gcode_num = parse_int(num_buf);
            }
        }

        // Classify based on G-code number
        if (gcode_num == 0 || gcode_num == 1) return LINEAR;
        if (gcode_num == 2 || gcode_num == 3) return ARC;
        if (gcode_num == 4) return DWELL;
        if (gcode_num == 10) return PLACEMENT;
        if (gcode_num == 28) return HOME;
        if (gcode_num == 21) return METRIC;
        if (gcode_num == 90) return ABSOLUTE;
        if (gcode_num == 91) return RELATIVE;
        if (gcode_num == 92) return OFFSET;
        if (gcode_num == 93) return FEEDRATE;
        if (gcode_num == 94) return FEEDMM;
        if (gcode_num == 98) return RETURN;
        return LINEAR;
    }

    // Parse rotation string (C-style)
    void parse_rotation(const char* line, char* rotation_out, int max_len) {
        rotation_out[0] = '\0';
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
    }

private:
    NCFileData data_;
};

#endif // NC_PARSER_H