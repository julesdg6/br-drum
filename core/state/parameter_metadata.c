/**
 * BR-DRUM Parameter Metadata Implementation
 */

#include "parameter_metadata.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>

// ============================================================================
// Registry Management
// ============================================================================

br_drum_param_registry_t* br_drum_param_registry_create(void) {
    br_drum_param_registry_t* registry = (br_drum_param_registry_t*)calloc(1, sizeof(br_drum_param_registry_t));
    if (!registry) {
        return NULL;
    }
    registry->num_params = 0;
    return registry;
}

void br_drum_param_registry_destroy(br_drum_param_registry_t* registry) {
    if (registry) {
        free(registry);
    }
}

int br_drum_param_registry_register(br_drum_param_registry_t* registry, 
                                     const br_drum_param_def_t* param) {
    if (!registry || !param) {
        return BR_DRUM_ERROR_INVALID_PARAM;
    }
    
    // Check for duplicates
    if (br_drum_param_registry_find_by_id(registry, param->id) != NULL) {
        return BR_DRUM_ERROR_DUPLICATE_PARAM;
    }
    
    // Check capacity
    if (registry->num_params >= BR_DRUM_PARAM_REGISTRY_MAX_PARAMS) {
        return BR_DRUM_ERROR_BUFFER_TOO_SMALL;
    }
    
    // Add parameter
    registry->params[registry->num_params] = *param;
    registry->num_params++;
    
    return BR_DRUM_SUCCESS;
}

const br_drum_param_def_t* br_drum_param_registry_find_by_id(
    const br_drum_param_registry_t* registry, 
    const char* id
) {
    if (!registry || !id) {
        return NULL;
    }
    
    for (int i = 0; i < registry->num_params; i++) {
        if (strcmp(registry->params[i].id, id) == 0) {
            return &registry->params[i];
        }
    }
    
    return NULL;
}

const br_drum_param_def_t* br_drum_param_registry_get_by_index(
    const br_drum_param_registry_t* registry, 
    int index
) {
    if (!registry || index < 0 || index >= registry->num_params) {
        return NULL;
    }
    
    return &registry->params[index];
}

// ============================================================================
// Scaling and Value Processing
// ============================================================================

float br_drum_param_apply_scaling(float normalized, float min_value, 
                                   float max_value, 
                                   br_drum_scaling_curve_t curve) {
    // Clamp normalized value to [0.0, 1.0]
    if (normalized < 0.0f) normalized = 0.0f;
    if (normalized > 1.0f) normalized = 1.0f;
    
    switch (curve) {
        case BR_DRUM_SCALING_LINEAR:
            return min_value + (max_value - min_value) * normalized;
            
        case BR_DRUM_SCALING_EXPONENTIAL:
            // value = min * (max/min)^normalized
            if (min_value <= 0.0f) {
                // Fall back to linear if min is zero or negative
                return min_value + (max_value - min_value) * normalized;
            }
            return min_value * powf(max_value / min_value, normalized);
            
        case BR_DRUM_SCALING_LOGARITHMIC:
            // value = min * exp(normalized * ln(max/min))
            if (min_value <= 0.0f) {
                return min_value + (max_value - min_value) * normalized;
            }
            return min_value * expf(normalized * logf(max_value / min_value));
            
        case BR_DRUM_SCALING_S_CURVE:
            // Smooth S-curve using smoothstep function
            float t = normalized;
            float smooth = t * t * (3.0f - 2.0f * t);
            return min_value + (max_value - min_value) * smooth;
            
        default:
            return min_value + (max_value - min_value) * normalized;
    }
}

float br_drum_param_clamp(const br_drum_param_def_t* param, float value) {
    if (!param) {
        return value;
    }
    
    if (value < param->min_value) {
        return param->min_value;
    }
    if (value > param->max_value) {
        return param->max_value;
    }
    return value;
}

int br_drum_param_is_applicable(const br_drum_param_def_t* param, uint32_t engine) {
    if (!param) {
        return 0;
    }
    
    return (param->engine_mask & engine) != 0;
}

int br_drum_param_supports_automation(const br_drum_param_def_t* param) {
    if (!param) {
        return 0;
    }
    
    return param->automation_support != 0;
}

// ============================================================================
// Default Parameter Definitions
// ============================================================================

int br_drum_param_load_defaults(br_drum_param_registry_t* registry) {
    if (!registry) {
        return BR_DRUM_ERROR_INVALID_PARAM;
    }
    
    // TR-808 Kick parameters
    br_drum_param_def_t kick_decay = {
        .id = "kick_808.decay",
        .display_name = "Decay",
        .description = "Decay time for 808 kick drum",
        .min_value = 10.0f,
        .max_value = 2000.0f,
        .default_value = 400.0f,
        .unit = "ms",
        .scaling_curve = BR_DRUM_SCALING_LOGARITHMIC,
        .step_size = 1.0f,
        .automation_support = 1,
        .engine_mask = BR_DRUM_ENGINE_MASK_ANALOGUE | BR_DRUM_ENGINE_MASK_TR808
    };
    br_drum_param_registry_register(registry, &kick_decay);
    
    br_drum_param_def_t kick_start_freq = {
        .id = "kick_808.start_freq",
        .display_name = "Start Frequency",
        .description = "Starting frequency for pitch envelope",
        .min_value = 20.0f,
        .max_value = 200.0f,
        .default_value = 60.0f,
        .unit = "Hz",
        .scaling_curve = BR_DRUM_SCALING_LINEAR,
        .step_size = 0.1f,
        .automation_support = 1,
        .engine_mask = BR_DRUM_ENGINE_MASK_ANALOGUE | BR_DRUM_ENGINE_MASK_TR808
    };
    br_drum_param_registry_register(registry, &kick_start_freq);
    
    br_drum_param_def_t kick_end_freq = {
        .id = "kick_808.end_freq",
        .display_name = "End Frequency",
        .description = "Ending frequency for pitch envelope",
        .min_value = 20.0f,
        .max_value = 200.0f,
        .default_value = 40.0f,
        .unit = "Hz",
        .scaling_curve = BR_DRUM_SCALING_LINEAR,
        .step_size = 0.1f,
        .automation_support = 1,
        .engine_mask = BR_DRUM_ENGINE_MASK_ANALOGUE | BR_DRUM_ENGINE_MASK_TR808
    };
    br_drum_param_registry_register(registry, &kick_end_freq);
    
    // TR-909 Snare parameters
    br_drum_param_def_t snare_tone = {
        .id = "snare_909.tone_freq",
        .display_name = "Tone Frequency",
        .description = "Tonal component frequency",
        .min_value = 100.0f,
        .max_value = 400.0f,
        .default_value = 180.0f,
        .unit = "Hz",
        .scaling_curve = BR_DRUM_SCALING_LINEAR,
        .step_size = 1.0f,
        .automation_support = 1,
        .engine_mask = BR_DRUM_ENGINE_MASK_ANALOGUE | BR_DRUM_ENGINE_MASK_TR909
    };
    br_drum_param_registry_register(registry, &snare_tone);
    
    br_drum_param_def_t snare_noise = {
        .id = "snare_909.noise_ratio",
        .display_name = "Noise Ratio",
        .description = "Ratio of noise to tone (0=tone only, 1=noise only)",
        .min_value = 0.0f,
        .max_value = 1.0f,
        .default_value = 0.7f,
        .unit = "",
        .scaling_curve = BR_DRUM_SCALING_LINEAR,
        .step_size = 0.01f,
        .automation_support = 1,
        .engine_mask = BR_DRUM_ENGINE_MASK_ANALOGUE | BR_DRUM_ENGINE_MASK_TR909
    };
    br_drum_param_registry_register(registry, &snare_noise);
    
    // Generic hi-hat parameters
    br_drum_param_def_t hihat_decay = {
        .id = "hihat.decay",
        .display_name = "Decay",
        .description = "Hi-hat decay time",
        .min_value = 10.0f,
        .max_value = 1000.0f,
        .default_value = 50.0f,
        .unit = "ms",
        .scaling_curve = BR_DRUM_SCALING_LOGARITHMIC,
        .step_size = 1.0f,
        .automation_support = 1,
        .engine_mask = BR_DRUM_ENGINE_MASK_ANALOGUE | BR_DRUM_ENGINE_MASK_TR808 | BR_DRUM_ENGINE_MASK_TR909
    };
    br_drum_param_registry_register(registry, &hihat_decay);
    
    br_drum_param_def_t hihat_brightness = {
        .id = "hihat.brightness",
        .display_name = "Brightness",
        .description = "High-frequency content emphasis",
        .min_value = 0.0f,
        .max_value = 1.0f,
        .default_value = 0.8f,
        .unit = "",
        .scaling_curve = BR_DRUM_SCALING_LINEAR,
        .step_size = 0.01f,
        .automation_support = 1,
        .engine_mask = BR_DRUM_ENGINE_MASK_ANALOGUE | BR_DRUM_ENGINE_MASK_TR808 | BR_DRUM_ENGINE_MASK_TR909
    };
    br_drum_param_registry_register(registry, &hihat_brightness);
    
    return BR_DRUM_SUCCESS;
}

// ============================================================================
// Serialization
// ============================================================================

int br_drum_param_serialize(const br_drum_param_def_t* param, 
                            char* buffer, size_t buffer_size) {
    if (!param || !buffer || buffer_size < 256) {
        return BR_DRUM_ERROR_INVALID_PARAM;
    }
    
    const char* scaling_names[] = {"linear", "exponential", "logarithmic", "s-curve"};
    
    int len = snprintf(buffer, buffer_size,
        "{\n"
        "  \"id\": \"%s\",\n"
        "  \"display_name\": \"%s\",\n"
        "  \"description\": \"%s\",\n"
        "  \"min_value\": %.3f,\n"
        "  \"max_value\": %.3f,\n"
        "  \"default_value\": %.3f,\n"
        "  \"unit\": \"%s\",\n"
        "  \"scaling_curve\": \"%s\",\n"
        "  \"step_size\": %.3f,\n"
        "  \"automation_support\": %s,\n"
        "  \"engine_mask\": %u\n"
        "}",
        param->id,
        param->display_name,
        param->description,
        param->min_value,
        param->max_value,
        param->default_value,
        param->unit,
        scaling_names[param->scaling_curve],
        param->step_size,
        param->automation_support ? "true" : "false",
        param->engine_mask
    );
    
    if (len < 0 || (size_t)len >= buffer_size) {
        return BR_DRUM_ERROR_BUFFER_TOO_SMALL;
    }
    
    return len;
}

int br_drum_param_deserialize(const char* json, br_drum_param_def_t* param) {
    if (!json || !param) {
        return BR_DRUM_ERROR_INVALID_PARAM;
    }
    
    // Simple parser for JSON-like format
    // In production, use a proper JSON library like cJSON
    
    memset(param, 0, sizeof(*param));
    
    // Extract ID
    const char* id_start = strstr(json, "\"id\":");
    if (id_start) {
        id_start = strchr(id_start + 5, '"');
        if (id_start) {
            id_start++;
            const char* id_end = strchr(id_start, '"');
            if (id_end && (id_end - id_start) < BR_DRUM_PARAM_ID_MAX_LEN) {
                strncpy(param->id, id_start, id_end - id_start);
                param->id[id_end - id_start] = '\0';
            }
        }
    }
    
    // Extract display_name
    const char* name_start = strstr(json, "\"display_name\":");
    if (name_start) {
        name_start = strchr(name_start + 15, '"');
        if (name_start) {
            name_start++;
            const char* name_end = strchr(name_start, '"');
            if (name_end && (name_end - name_start) < BR_DRUM_PARAM_NAME_MAX_LEN) {
                strncpy(param->display_name, name_start, name_end - name_start);
                param->display_name[name_end - name_start] = '\0';
            }
        }
    }
    
    // Extract min_value
    const char* min_start = strstr(json, "\"min_value\":");
    if (min_start) {
        param->min_value = strtof(min_start + 12, NULL);
    }
    
    // Extract max_value
    const char* max_start = strstr(json, "\"max_value\":");
    if (max_start) {
        param->max_value = strtof(max_start + 12, NULL);
    }
    
    // Extract default_value
    const char* def_start = strstr(json, "\"default_value\":");
    if (def_start) {
        param->default_value = strtof(def_start + 16, NULL);
    }
    
    // Extract unit
    const char* unit_start = strstr(json, "\"unit\":");
    if (unit_start) {
        unit_start = strchr(unit_start + 7, '"');
        if (unit_start) {
            unit_start++;
            const char* unit_end = strchr(unit_start, '"');
            if (unit_end && (unit_end - unit_start) < BR_DRUM_PARAM_UNIT_MAX_LEN) {
                strncpy(param->unit, unit_start, unit_end - unit_start);
                param->unit[unit_end - unit_start] = '\0';
            }
        }
    }
    
    // Extract scaling_curve
    const char* curve_start = strstr(json, "\"scaling_curve\":");
    if (curve_start) {
        if (strstr(curve_start, "linear")) param->scaling_curve = BR_DRUM_SCALING_LINEAR;
        else if (strstr(curve_start, "exponential")) param->scaling_curve = BR_DRUM_SCALING_EXPONENTIAL;
        else if (strstr(curve_start, "logarithmic")) param->scaling_curve = BR_DRUM_SCALING_LOGARITHMIC;
        else if (strstr(curve_start, "s-curve")) param->scaling_curve = BR_DRUM_SCALING_S_CURVE;
    }
    
    // Extract step_size
    const char* step_start = strstr(json, "\"step_size\":");
    if (step_start) {
        param->step_size = strtof(step_start + 12, NULL);
    }
    
    // Extract automation_support
    const char* auto_start = strstr(json, "\"automation_support\":");
    if (auto_start) {
        param->automation_support = (strstr(auto_start, "true") != NULL) ? 1 : 0;
    }
    
    return BR_DRUM_SUCCESS;
}