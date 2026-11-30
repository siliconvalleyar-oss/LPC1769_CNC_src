#ifndef NC_PARSER_H
#define NC_PARSER_H

#include <cstdint>
#include <cstring>

namespace CNC {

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
    ENDFILE,     // G30/M30 - fin de programa
    TAPPING,     // G84 - roscado
    ABSOLUTE_VAL,// alias para ABSOLUTE
    RELATIVE_VAL // alias para RELATIVE
};

// Maximum counts for parsed data
#define MAX_PARSED_MOVES 100
#define MAX_PARSED_COMPONENTS 100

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
};

// Classificador NCParser
class NCParser {
public:
    NCParser();
    ~NCParser();

    // Parse NC/ G-code file content (C-style string)
    bool parse_file(const char* content);

    // Get parsed data
    const NCFileData& get_data() const { return data_; }

    // Extract component positions (for pick-and-place)
    // Fills components array, returns number actually filled
    int get_components(NCComponent* components, int max_components) const;

    // Extract movement points
    // Fills moves array, returns number actually filled
    int get_moves(NCPoint* moves, int max_moves) const;

    // Check if file uses metric units
    bool is_metric() const { return data_.metric; }

    // Get default feed rate multiplier
    float get_feed_rate() const { return data_.feed_rate_multiplier; }

    // Get count of a specific G-code type
    int get_gcode_count(GCodeType type) const;

    // Get human-readable name for GCodeType
    const char* gcode_name(GCodeType type);

private:
    NCFileData data_;

    // Parse a single G-code line (C-style)
    void parse_line(const char* line);

    // Extract X,Y,Z,E,F values from a line
    bool extract_coords(const char* line, float& x, float& y, float& z, float& e, float& f);

    // Determine if line is a component placement command
    bool is_placement_command(const char* line, NCComponent& comp);

    // Classify G-code type
    GCodeType classify_gcode(const char* line);

    // Parse rotation string (C-style)
    void parse_rotation(const char* line, char* rotation_out, int max_len);
};

} // namespace CNC

#endif // NC_PARSER_H