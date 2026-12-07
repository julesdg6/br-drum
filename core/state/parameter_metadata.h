/**
 * BR-DRUM Parameter Metadata System
 * 
 * Shared parameter definitions with stable IDs for cross-platform consistency.
 * Every instrument parameter has a common definition driving all platform UIs.
 */

#ifndef BR_DRUM_PARAMETER_METADATA_H
#define BR_DRUM_PARAMETER_METADATA_H

#include <stdint.h>
#include <stddef.h>

// ============================================================================
// Constants and Definitions
// ============================================================================

#define BR_DRUM_PARAM_ID_MAX_LEN 64
#define BR_DRUM_PARAM_NAME_MAX_LEN 64
#define BR_DRUM_PARAM_DESC_MAX_LEN 256
#define BR_DRUM_PARAM_UNIT_MAX_LEN 16
#define BR_DRUM_PARAM_REGISTRY_MAX_PARAMS 256

// Engine type masks (bitmask for applicability) - using different prefix to avoid conflict with enum
#define BR_DRUM_ENGINE_MASK_ANALOGUE    (1 << 0)
#define BR_DRUM_ENGINE_MASK_TR808       (1 << 1)
#define BR_DRUM_ENGINE_MASK_TR909       (1 << 2)
#define BR_DRUM_ENGINE_MASK_LINNRUM     (1 << 3)
#define BR_DRUM_ENGINE_MASK_PCM         (1 << 4)
#define BR_DRUM_ENGINE_MASK_FM          (1 << 5)

// Scaling curve types
typedef enum {
    BR_DRUM_SCALING_LINEAR = 0,       ///< Linear: value = min + (max - min) * normalized
    BR_DRUM_SCALING_EXPONENTIAL = 1,  ///< Exponential: value = min * (max/min)^normalized
    BR_DRUM_SCALING_LOGARITHMIC = 2,  ///< Logarithmic: value = min * exp(normalized * ln(max/min))
    BR_DRUM_SCALING_S_CURVE = 3       ///< S-curve: smooth transition at endpoints
} br_drum_scaling_curve_t;

// Error codes
#define BR_DRUM_SUCCESS 0
#define BR_DRUM_ERROR_INVALID_PARAM -1
#define BR_DRUM_ERROR_DUPLICATE_PARAM -2
#define BR_DRUM_ERROR_NOT_FOUND -3
#define BR_DRUM_ERROR_BUFFER_TOO_SMALL -4

// ============================================================================
// Data Structures
// ============================================================================

/**
 * Parameter definition with complete metadata
 */
typedef struct {
    char id[BR_DRUM_PARAM_ID_MAX_LEN];           ///< Stable identifier (e.g., "kick_808.decay")
    char display_name[BR_DRUM_PARAM_NAME_MAX_LEN]; ///< Human-readable name
    char description[BR_DRUM_PARAM_DESC_MAX_LEN]; ///< Detailed description
    
    float min_value;                              ///< Minimum value
    float max_value;                              ///< Maximum value
    float default_value;                          ///< Default value
    
    char unit[BR_DRUM_PARAM_UNIT_MAX_LEN];        ///< Unit (e.g., "ms", "Hz", "%")
    
    br_drum_scaling_curve_t scaling_curve;        ///< Scaling curve type
    float step_size;                              ///< Step size for discrete controls
    
    int automation_support;                       ///< 1 if parameter supports automation
    uint32_t engine_mask;                         ///< Bitmask of applicable engines
} br_drum_param_def_t;

/**
 * Parameter value (for kit/instrument definitions)
 */
typedef struct {
    char param_id[BR_DRUM_PARAM_ID_MAX_LEN];     ///< Parameter ID
    float value;                                  ///< Current value
} br_drum_param_value_t;

/**
 * Parameter registry (holds all known parameter definitions)
 */
typedef struct {
    br_drum_param_def_t params[BR_DRUM_PARAM_REGISTRY_MAX_PARAMS];
    int num_params;                               ///< Number of registered parameters
} br_drum_param_registry_t;

// ============================================================================
// API Functions
// ============================================================================

/**
 * Create a new parameter registry
 * 
 * @return Registry handle, or NULL on failure
 */
br_drum_param_registry_t* br_drum_param_registry_create(void);

/**
 * Destroy a parameter registry
 * 
 * @param registry Registry to destroy
 */
void br_drum_param_registry_destroy(br_drum_param_registry_t* registry);

/**
 * Register a parameter definition
 * 
 * @param registry Registry to add to
 * @param param Parameter definition to register
 * @return 0 on success, negative error code on failure
 */
int br_drum_param_registry_register(br_drum_param_registry_t* registry, 
                                     const br_drum_param_def_t* param);

/**
 * Find parameter by stable ID
 * 
 * @param registry Registry to search
 * @param id Parameter ID (e.g., "kick_808.decay")
 * @return Pointer to parameter definition, or NULL if not found
 */
const br_drum_param_def_t* br_drum_param_registry_find_by_id(
    const br_drum_param_registry_t* registry, 
    const char* id
);

/**
 * Get parameter by index
 * 
 * @param registry Registry to search
 * @param index Parameter index (0-based)
 * @return Pointer to parameter definition, or NULL if index out of range
 */
const br_drum_param_def_t* br_drum_param_registry_get_by_index(
    const br_drum_param_registry_t* registry, 
    int index
);

/**
 * Apply scaling curve to normalized value [0.0-1.0]
 * 
 * @param normalized Normalized value (0.0 to 1.0)
 * @param min_value Minimum output value
 * @param max_value Maximum output value
 * @param curve Scaling curve type
 * @return Scaled value
 */
float br_drum_param_apply_scaling(float normalized, float min_value, 
                                   float max_value, 
                                   br_drum_scaling_curve_t curve);

/**
 * Clamp value to parameter's valid range
 * 
 * @param param Parameter definition
 * @param value Value to clamp
 * @return Clamped value
 */
float br_drum_param_clamp(const br_drum_param_def_t* param, float value);

/**
 * Check if parameter is applicable to given engine
 * 
 * @param param Parameter definition
 * @param engine Engine type (use BR_DRUM_ENGINE_* masks)
 * @return 1 if applicable, 0 otherwise
 */
int br_drum_param_is_applicable(const br_drum_param_def_t* param, uint32_t engine);

/**
 * Check if parameter supports automation
 * 
 * @param param Parameter definition
 * @return 1 if supports automation, 0 otherwise
 */
int br_drum_param_supports_automation(const br_drum_param_def_t* param);

/**
 * Load built-in default parameter definitions
 * 
 * Loads common parameters for TR-808, TR-909, LinnDrum, etc.
 * 
 * @param registry Registry to load into
 * @return 0 on success, negative error code on failure
 */
int br_drum_param_load_defaults(br_drum_param_registry_t* registry);

/**
 * Serialize parameter definition to JSON-like format
 * 
 * @param param Parameter to serialize
 * @param buffer Output buffer
 * @param buffer_size Size of output buffer
 * @return Number of bytes written, or negative error code
 */
int br_drum_param_serialize(const br_drum_param_def_t* param, 
                            char* buffer, size_t buffer_size);

/**
 * Deserialize parameter definition from JSON-like format
 * 
 * @param json Input JSON string
 * @param param Output parameter structure
 * @return 0 on success, negative error code on failure
 */
int br_drum_param_deserialize(const char* json, br_drum_param_def_t* param);

#endif // BR_DRUM_PARAMETER_METADATA_H