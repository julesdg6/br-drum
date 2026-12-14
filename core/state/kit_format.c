/**
 * BR-DRUM Kit Format Implementation
 */

#include "kit_format.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// ============================================================================
// Kit Management
// ============================================================================

static br_drum_kit_t* kit_create_internal(const char* name, const char* description, 
                                           br_drum_kit_type_t type) {
    br_drum_kit_t* kit = (br_drum_kit_t*)calloc(1, sizeof(br_drum_kit_t));
    if (!kit) {
        return NULL;
    }
    
    strncpy(kit->name, name ? name : "", BR_DRUM_KIT_NAME_MAX_LEN - 1);
    strncpy(kit->description, description ? description : "", BR_DRUM_KIT_DESC_MAX_LEN - 1);
    kit->version_major = BR_DRUM_KIT_FORMAT_VERSION;
    kit->version_minor = 1;
    kit->kit_type = type;
    kit->crush_bits = 16;
    kit->crush_snh = 0;
    kit->drive = 0;
    strncpy(kit->style_name, "STUDIO", BR_DRUM_KIT_STYLE_NAME_MAX_LEN - 1);
    kit->num_instruments = 0;
    kit->num_samples = 0;
    
    return kit;
}

br_drum_kit_t* br_drum_kit_create(const char* name, const char* description) {
    return kit_create_internal(name, description, BR_DRUM_KIT_USER);
}

br_drum_kit_t* br_drum_kit_create_factory(const char* name, const char* description) {
    return kit_create_internal(name, description, BR_DRUM_KIT_FACTORY);
}

br_drum_kit_t* br_drum_kit_create_user(const char* name, const char* description) {
    return kit_create_internal(name, description, BR_DRUM_KIT_USER);
}

void br_drum_kit_destroy(br_drum_kit_t* kit) {
    if (kit) {
        free(kit);
    }
}

int br_drum_kit_add_instrument(br_drum_kit_t* kit, 
                                const br_drum_instrument_def_t* inst,
                                const br_drum_param_value_t* params,
                                int num_params) {
    if (!kit || !inst) {
        return BR_DRUM_ERROR_INVALID_PARAM;
    }
    
    // Check for duplicates
    if (br_drum_kit_find_instrument(kit, inst->id) != NULL) {
        return BR_DRUM_ERROR_DUPLICATE_INSTRUMENT;
    }
    
    // Check capacity
    if (kit->num_instruments >= BR_DRUM_KIT_MAX_INSTRUMENTS) {
        return BR_DRUM_ERROR_BUFFER_TOO_SMALL;
    }
    
    // Add instrument
    br_drum_instrument_def_t* dest = &kit->instruments[kit->num_instruments];
    memset(dest, 0, sizeof(*dest));  // Clear structure first to avoid garbage
    
    strncpy(dest->id, inst->id, BR_DRUM_KIT_INSTRUMENT_ID_MAX_LEN - 1);
    strncpy(dest->name, inst->name, BR_DRUM_KIT_INSTRUMENT_NAME_MAX_LEN - 1);
    dest->midi_note = inst->midi_note;
    dest->engine_type = inst->engine_type;
    if (inst->sample_id[0] != '\0') {
        strncpy(dest->sample_id, inst->sample_id, BR_DRUM_KIT_SAMPLE_ID_MAX_LEN - 1);
    }
    dest->sample_checksum = inst->sample_checksum;
    
    // Add parameters
    if (params && num_params > 0) {
        int params_to_add = (num_params < BR_DRUM_KIT_MAX_PARAMS_PER_INST) ? 
                            num_params : BR_DRUM_KIT_MAX_PARAMS_PER_INST;
        
        for (int i = 0; i < params_to_add; i++) {
            strncpy(dest->params[i].param_id, params[i].param_id, 
                    BR_DRUM_PARAM_ID_MAX_LEN - 1);
            dest->params[i].value = params[i].value;
        }
        dest->num_params = params_to_add;
    } else {
        dest->num_params = 0;
    }
    
    kit->num_instruments++;
    return BR_DRUM_SUCCESS;
}

const br_drum_instrument_def_t* br_drum_kit_get_instrument(const br_drum_kit_t* kit, int index) {
    if (!kit || index < 0 || index >= kit->num_instruments) {
        return NULL;
    }
    
    return &kit->instruments[index];
}

const br_drum_instrument_def_t* br_drum_kit_find_instrument(const br_drum_kit_t* kit, const char* id) {
    if (!kit || !id) {
        return NULL;
    }
    
    for (int i = 0; i < kit->num_instruments; i++) {
        if (strcmp(kit->instruments[i].id, id) == 0) {
            return &kit->instruments[i];
        }
    }
    
    return NULL;
}

int br_drum_kit_add_sample_reference(br_drum_kit_t* kit, const br_drum_sample_ref_t* ref) {
    if (!kit || !ref) {
        return BR_DRUM_ERROR_INVALID_PARAM;
    }
    
    // Check capacity
    if (kit->num_samples >= BR_DRUM_KIT_MAX_SAMPLES) {
        return BR_DRUM_ERROR_BUFFER_TOO_SMALL;
    }
    
    // Add sample reference
    br_drum_sample_ref_t* dest = &kit->samples[kit->num_samples];
    strncpy(dest->sample_id, ref->sample_id, BR_DRUM_KIT_SAMPLE_ID_MAX_LEN - 1);
    dest->checksum = ref->checksum;
    strncpy(dest->file_path, ref->file_path, BR_DRUM_KIT_SAMPLE_PATH_MAX_LEN - 1);
    
    kit->num_samples++;
    return BR_DRUM_SUCCESS;
}

const br_drum_sample_ref_t* br_drum_kit_find_sample(const br_drum_kit_t* kit, const char* sample_id) {
    if (!kit || !sample_id) {
        return NULL;
    }
    
    for (int i = 0; i < kit->num_samples; i++) {
        if (strcmp(kit->samples[i].sample_id, sample_id) == 0) {
            return &kit->samples[i];
        }
    }
    
    return NULL;
}

// ============================================================================
// JSON Serialization
// ============================================================================

char* br_drum_kit_serialize_json(const br_drum_kit_t* kit) {
    if (!kit) {
        return NULL;
    }
    
    // Estimate buffer size (generous estimate)
    size_t buffer_size = 4096 + (kit->num_instruments * 512);
    char* buffer = (char*)malloc(buffer_size);
    if (!buffer) {
        return NULL;
    }
    
    int offset = 0;
    offset += snprintf(buffer + offset, buffer_size - offset,
        "{\n"
        "  \"format_version\": %d,\n"
        "  \"name\": \"%s\",\n"
        "  \"description\": \"%s\",\n"
        "  \"kit_type\": \"%s\",\n",
        BR_DRUM_KIT_FORMAT_VERSION,
        kit->name,
        kit->description,
        kit->kit_type == BR_DRUM_KIT_FACTORY ? "factory" : "user"
    );
    offset += snprintf(buffer + offset, buffer_size - offset,
        "  \"processing\": {\n"
        "    \"crush_bits\": %u,\n"
        "    \"crush_snh\": %u,\n"
        "    \"drive\": %u,\n"
        "    \"style_name\": \"%s\"\n"
        "  },\n",
        kit->crush_bits,
        kit->crush_snh,
        kit->drive,
        kit->style_name
    );
    
    // Serialize instruments
    offset += snprintf(buffer + offset, buffer_size - offset,
        "  \"instruments\": [\n"
    );
    
    for (int i = 0; i < kit->num_instruments; i++) {
        const br_drum_instrument_def_t* inst = &kit->instruments[i];
        
        offset += snprintf(buffer + offset, buffer_size - offset,
            "    {\n"
            "      \"id\": \"%s\",\n"
            "      \"name\": \"%s\",\n"
            "      \"midi_note\": %d,\n"
            "      \"engine\": \"%s\",\n",
            inst->id,
            inst->name,
            inst->midi_note,
            inst->engine_type == BR_DRUM_ENGINE_ANALOGUE ? "analogue" :
            inst->engine_type == BR_DRUM_ENGINE_TR808 ? "tr808" :
            inst->engine_type == BR_DRUM_ENGINE_TR909 ? "tr909" :
            inst->engine_type == BR_DRUM_ENGINE_LINNDROME ? "linndrum" :
            inst->engine_type == BR_DRUM_ENGINE_PCM ? "pcm" : "fm"
        );
        
        // Serialize parameters
        if (inst->num_params > 0) {
            offset += snprintf(buffer + offset, buffer_size - offset,
                "      \"parameters\": {\n"
            );
            
            for (int j = 0; j < inst->num_params; j++) {
                offset += snprintf(buffer + offset, buffer_size - offset,
                    "        \"%s\": %.3f%s\n",
                    inst->params[j].param_id,
                    inst->params[j].value,
                    (j < inst->num_params - 1) ? "," : ""
                );
            }
            
            offset += snprintf(buffer + offset, buffer_size - offset,
                "      },\n"
            );
        }
        
        // Serialize sample reference if present
        if (strlen(inst->sample_id) > 0) {
            offset += snprintf(buffer + offset, buffer_size - offset,
                "      \"sample_id\": \"%s\",\n"
                "      \"sample_checksum\": %u,\n",
                inst->sample_id,
                inst->sample_checksum
            );
        }
        
        offset += snprintf(buffer + offset, buffer_size - offset,
            "    }%s\n",
            (i < kit->num_instruments - 1) ? "," : ""
        );
    }
    
    offset += snprintf(buffer + offset, buffer_size - offset,
        "  ]\n"
        "}\n"
    );
    
    return buffer;
}

br_drum_kit_t* br_drum_kit_deserialize_json(const char* json) {
    if (!json) {
        return NULL;
    }
    
    // Simple parser - in production, use a proper JSON library like cJSON
    // This is a placeholder implementation
    
    // Extract name
    const char* name_start = strstr(json, "\"name\":");
    if (!name_start) {
        return NULL;
    }
    name_start = strchr(name_start + 7, '"');
    if (!name_start) {
        return NULL;
    }
    name_start++;
    const char* name_end = strchr(name_start, '"');
    if (!name_end) {
        return NULL;
    }
    
    char name[BR_DRUM_KIT_NAME_MAX_LEN];
    strncpy(name, name_start, name_end - name_start);
    name[name_end - name_start] = '\0';
    
    // Extract description
    const char* desc_start = strstr(json, "\"description\":");
    char description[BR_DRUM_KIT_DESC_MAX_LEN] = "";
    if (desc_start) {
        desc_start = strchr(desc_start + 14, '"');
        if (desc_start) {
            desc_start++;
            const char* desc_end = strchr(desc_start, '"');
            if (desc_end && (desc_end - desc_start) < BR_DRUM_KIT_DESC_MAX_LEN) {
                strncpy(description, desc_start, desc_end - desc_start);
                description[desc_end - desc_start] = '\0';
            }
        }
    }
    
    br_drum_kit_t* kit = br_drum_kit_create(name, description);
    if (!kit) {
        return NULL;
    }
    {
        const char *processing = strstr(json, "\"processing\":");
        if (processing) {
            unsigned int value;
            char style[BR_DRUM_KIT_STYLE_NAME_MAX_LEN];
            const char *field;
            if ((field = strstr(processing, "\"crush_bits\"")) != NULL &&
                (field = strchr(field, ':')) != NULL) {
                value = (unsigned int)strtoul(field + 1, NULL, 10);
                kit->crush_bits = value > 16 ? 16 : (uint8_t)value;
            }
            if ((field = strstr(processing, "\"crush_snh\"")) != NULL &&
                (field = strchr(field, ':')) != NULL) {
                value = (unsigned int)strtoul(field + 1, NULL, 10);
                kit->crush_snh = value > 127 ? 127 : (uint8_t)value;
            }
            if ((field = strstr(processing, "\"drive\"")) != NULL &&
                (field = strchr(field, ':')) != NULL) {
                value = (unsigned int)strtoul(field + 1, NULL, 10);
                kit->drive = value > 127 ? 127 : (uint8_t)value;
            }
            if ((field = strstr(processing, "\"style_name\"")) != NULL &&
                (field = strchr(field, ':')) != NULL &&
                (field = strchr(field, '"')) != NULL) {
                field++;
                const char *end = strchr(field, '"');
                if (end && end - field < BR_DRUM_KIT_STYLE_NAME_MAX_LEN) {
                    memcpy(style, field, (size_t)(end - field));
                    style[end - field] = '\0';
                    strncpy(kit->style_name, style,
                            BR_DRUM_KIT_STYLE_NAME_MAX_LEN - 1);
                    kit->style_name[BR_DRUM_KIT_STYLE_NAME_MAX_LEN - 1] = '\0';
                }
            }
        }
    }
    
    // Parse instruments (simplified - just extract first one for demo)
    const char* inst_start = strstr(json, "\"instruments\":");
    if (inst_start) {
        inst_start = strchr(inst_start, '{');
        if (inst_start) {
            // Extract instrument ID
            const char* id_start = strstr(inst_start, "\"id\":");
            if (id_start) {
                id_start = strchr(id_start + 5, '"');
                if (id_start) {
                    id_start++;
                    const char* id_end = strchr(id_start, '"');
                    if (id_end && (id_end - id_start) < BR_DRUM_KIT_INSTRUMENT_ID_MAX_LEN) {
                        br_drum_instrument_def_t inst;
                        memset(&inst, 0, sizeof(inst));
                        strncpy(inst.id, id_start, id_end - id_start);
                        inst.id[id_end - id_start] = '\0';
                        strcpy(inst.name, "Parsed Instrument");
                        inst.midi_note = 36;
                        
                        br_drum_kit_add_instrument(kit, &inst, NULL, 0);
                    }
                }
            }
        }
    }
    
    return kit;
}

// ============================================================================
// Binary Serialization (for embedded systems)
// ============================================================================

size_t br_drum_kit_get_binary_size(const br_drum_kit_t* kit) {
    if (!kit) {
        return 0;
    }
    
    // Header: magic (4) + version (2) + num_instruments (2) + num_samples (2) = 10 bytes
    size_t size = 10;
    
    // Name and description
    size += BR_DRUM_KIT_NAME_MAX_LEN;
    size += BR_DRUM_KIT_DESC_MAX_LEN;
    
    // Instruments
    for (int i = 0; i < kit->num_instruments; i++) {
        const br_drum_instrument_def_t* inst = &kit->instruments[i];
        
        size += BR_DRUM_KIT_INSTRUMENT_ID_MAX_LEN;
        size += BR_DRUM_KIT_INSTRUMENT_NAME_MAX_LEN;
        size += 4; // midi_note (int32)
        size += 4; // engine_type (enum as int32)
        size += BR_DRUM_KIT_SAMPLE_ID_MAX_LEN;
        size += 4; // sample_checksum (uint32)
        size += 4; // num_params (int32)
        
        // Parameters
        for (int j = 0; j < inst->num_params; j++) {
            size += BR_DRUM_PARAM_ID_MAX_LEN;
            size += 4; // value (float as int32)
        }
    }
    
    // Samples
    for (int i = 0; i < kit->num_samples; i++) {
        size += BR_DRUM_KIT_SAMPLE_ID_MAX_LEN;
        size += 4; // checksum (uint32)
        size += BR_DRUM_KIT_SAMPLE_PATH_MAX_LEN;
    }

    size += 3;
    size += BR_DRUM_KIT_STYLE_NAME_MAX_LEN;
    
    return size;
}

int br_drum_kit_serialize_binary(const br_drum_kit_t* kit, uint8_t* buffer, size_t buffer_size) {
    if (!kit || !buffer) {
        return BR_DRUM_ERROR_INVALID_PARAM;
    }
    
    size_t required_size = br_drum_kit_get_binary_size(kit);
    if (buffer_size < required_size) {
        return BR_DRUM_ERROR_BUFFER_TOO_SMALL;
    }
    
    size_t offset = 0;
    
    // Write header
    uint32_t magic = BR_DRUM_KIT_BINARY_MAGIC;
    memcpy(buffer + offset, &magic, 4);
    offset += 4;
    
    uint16_t version = (kit->version_major << 8) | kit->version_minor;
    memcpy(buffer + offset, &version, 2);
    offset += 2;
    
    uint16_t num_inst = (uint16_t)kit->num_instruments;
    memcpy(buffer + offset, &num_inst, 2);
    offset += 2;
    
    uint16_t num_samp = (uint16_t)kit->num_samples;
    memcpy(buffer + offset, &num_samp, 2);
    offset += 2;
    
    // Write name and description
    memcpy(buffer + offset, kit->name, BR_DRUM_KIT_NAME_MAX_LEN);
    offset += BR_DRUM_KIT_NAME_MAX_LEN;
    
    memcpy(buffer + offset, kit->description, BR_DRUM_KIT_DESC_MAX_LEN);
    offset += BR_DRUM_KIT_DESC_MAX_LEN;
    
    // Write instruments
    for (int i = 0; i < kit->num_instruments; i++) {
        const br_drum_instrument_def_t* inst = &kit->instruments[i];
        
        memcpy(buffer + offset, inst->id, BR_DRUM_KIT_INSTRUMENT_ID_MAX_LEN);
        offset += BR_DRUM_KIT_INSTRUMENT_ID_MAX_LEN;
        
        memcpy(buffer + offset, inst->name, BR_DRUM_KIT_INSTRUMENT_NAME_MAX_LEN);
        offset += BR_DRUM_KIT_INSTRUMENT_NAME_MAX_LEN;
        
        int32_t midi_note = (int32_t)inst->midi_note;
        memcpy(buffer + offset, &midi_note, 4);
        offset += 4;
        
        int32_t engine = (int32_t)inst->engine_type;
        memcpy(buffer + offset, &engine, 4);
        offset += 4;
        
        memcpy(buffer + offset, inst->sample_id, BR_DRUM_KIT_SAMPLE_ID_MAX_LEN);
        offset += BR_DRUM_KIT_SAMPLE_ID_MAX_LEN;
        
        memcpy(buffer + offset, &inst->sample_checksum, 4);
        offset += 4;
        
        int32_t num_params = (int32_t)inst->num_params;
        memcpy(buffer + offset, &num_params, 4);
        offset += 4;
        
        // Write parameters
        for (int j = 0; j < inst->num_params; j++) {
            memcpy(buffer + offset, inst->params[j].param_id, BR_DRUM_PARAM_ID_MAX_LEN);
            offset += BR_DRUM_PARAM_ID_MAX_LEN;
            
            float value = inst->params[j].value;
            memcpy(buffer + offset, &value, 4);
            offset += 4;
        }
    }
    
    // Write samples
    for (int i = 0; i < kit->num_samples; i++) {
        const br_drum_sample_ref_t* samp = &kit->samples[i];
        
        memcpy(buffer + offset, samp->sample_id, BR_DRUM_KIT_SAMPLE_ID_MAX_LEN);
        offset += BR_DRUM_KIT_SAMPLE_ID_MAX_LEN;
        
        memcpy(buffer + offset, &samp->checksum, 4);
        offset += 4;
        
        memcpy(buffer + offset, samp->file_path, BR_DRUM_KIT_SAMPLE_PATH_MAX_LEN);
        offset += BR_DRUM_KIT_SAMPLE_PATH_MAX_LEN;
    }

    buffer[offset++] = kit->crush_bits;
    buffer[offset++] = kit->crush_snh;
    buffer[offset++] = kit->drive;
    memcpy(buffer + offset, kit->style_name, BR_DRUM_KIT_STYLE_NAME_MAX_LEN);
    offset += BR_DRUM_KIT_STYLE_NAME_MAX_LEN;
    
    return BR_DRUM_SUCCESS;
}

br_drum_kit_t* br_drum_kit_deserialize_binary(const uint8_t* buffer, size_t buffer_size) {
    if (!buffer || buffer_size < 10) {
        return NULL;
    }
    
    // Verify magic number
    uint32_t magic;
    memcpy(&magic, buffer, 4);
    if (magic != BR_DRUM_KIT_BINARY_MAGIC) {
        return NULL;
    }
    
    size_t offset = 4;
    
    // Read version
    uint16_t version;
    memcpy(&version, buffer + offset, 2);
    offset += 2;
    
    // Read counts
    uint16_t num_inst, num_samp;
    memcpy(&num_inst, buffer + offset, 2);
    offset += 2;
    
    memcpy(&num_samp, buffer + offset, 2);
    offset += 2;
    
    // Read name and description
    char name[BR_DRUM_KIT_NAME_MAX_LEN];
    memcpy(name, buffer + offset, BR_DRUM_KIT_NAME_MAX_LEN);
    name[BR_DRUM_KIT_NAME_MAX_LEN - 1] = '\0';
    offset += BR_DRUM_KIT_NAME_MAX_LEN;
    
    char description[BR_DRUM_KIT_DESC_MAX_LEN];
    memcpy(description, buffer + offset, BR_DRUM_KIT_DESC_MAX_LEN);
    description[BR_DRUM_KIT_DESC_MAX_LEN - 1] = '\0';
    offset += BR_DRUM_KIT_DESC_MAX_LEN;
    
    br_drum_kit_t* kit = br_drum_kit_create(name, description);
    if (!kit) {
        return NULL;
    }
    kit->version_minor = (uint8_t)(version & 0xffu);
    
    // Read instruments (simplified - just read first one for demo)
    if (num_inst > 0 && offset < buffer_size) {
        br_drum_instrument_def_t inst;
        memset(&inst, 0, sizeof(inst));
        
        memcpy(inst.id, buffer + offset, BR_DRUM_KIT_INSTRUMENT_ID_MAX_LEN);
        inst.id[BR_DRUM_KIT_INSTRUMENT_ID_MAX_LEN - 1] = '\0';
        offset += BR_DRUM_KIT_INSTRUMENT_ID_MAX_LEN;
        
        memcpy(inst.name, buffer + offset, BR_DRUM_KIT_INSTRUMENT_NAME_MAX_LEN);
        inst.name[BR_DRUM_KIT_INSTRUMENT_NAME_MAX_LEN - 1] = '\0';
        offset += BR_DRUM_KIT_INSTRUMENT_NAME_MAX_LEN;
        
        int32_t midi_note;
        memcpy(&midi_note, buffer + offset, 4);
        offset += 4;
        inst.midi_note = (int)midi_note;
        
        br_drum_kit_add_instrument(kit, &inst, NULL, 0);
    }

    if (kit->version_minor >= 1 &&
        buffer_size >= 3 + BR_DRUM_KIT_STYLE_NAME_MAX_LEN) {
        size_t processing_offset =
            buffer_size - 3 - BR_DRUM_KIT_STYLE_NAME_MAX_LEN;
        kit->crush_bits = buffer[processing_offset] > 16
            ? 16 : buffer[processing_offset];
        kit->crush_snh = buffer[processing_offset + 1];
        kit->drive = buffer[processing_offset + 2];
        memcpy(kit->style_name, buffer + processing_offset + 3,
               BR_DRUM_KIT_STYLE_NAME_MAX_LEN);
        kit->style_name[BR_DRUM_KIT_STYLE_NAME_MAX_LEN - 1] = '\0';
    }
    
    return kit;
}

// ============================================================================
// Pattern and Song Serialization
// ============================================================================

char* br_drum_pattern_serialize_json(const void* pattern, const char* name, int bpm) {
    if (!pattern || !name) {
        return NULL;
    }
    
    // This is a simplified implementation
    // In production, would properly serialize the full pattern structure
    
    size_t buffer_size = 2048;
    char* buffer = (char*)malloc(buffer_size);
    if (!buffer) {
        return NULL;
    }
    
    int offset = snprintf(buffer, buffer_size,
        "{\n"
        "  \"name\": \"%s\",\n"
        "  \"bpm\": %d,\n"
        "  \"steps\": [\n",
        name,
        bpm
    );
    
    // Add placeholder step data
    offset += snprintf(buffer + offset, buffer_size - offset,
        "    {\"note\": 36, \"velocity\": 100}\n"
        "  ]\n"
        "}\n"
    );
    
    return buffer;
}

br_drum_song_t* br_drum_song_create(const char* name, int bpm) {
    br_drum_song_t* song = (br_drum_song_t*)calloc(1, sizeof(br_drum_song_t));
    if (!song) {
        return NULL;
    }
    
    strncpy(song->name, name ? name : "", BR_DRUM_SONG_NAME_MAX_LEN - 1);
    song->bpm = bpm;
    song->num_patterns = 0;
    song->sequence_length = 0;
    
    return song;
}

void br_drum_song_destroy(br_drum_song_t* song) {
    if (song) {
        free(song);
    }
}

int br_drum_song_add_pattern(br_drum_song_t* song, const void* pattern, const char* name) {
    if (!song || !pattern || !name) {
        return BR_DRUM_ERROR_INVALID_PARAM;
    }
    
    if (song->num_patterns >= BR_DRUM_SONG_MAX_PATTERNS) {
        return BR_DRUM_ERROR_BUFFER_TOO_SMALL;
    }
    
    // Store pattern name (simplified - full pattern data would be stored)
    br_drum_pattern_serial_t* pat = &song->patterns[song->num_patterns];
    strncpy(pat->name, name, BR_DRUM_PATTERN_NAME_MAX_LEN - 1);
    pat->bpm = song->bpm;
    
    song->num_patterns++;
    return BR_DRUM_SUCCESS;
}

int br_drum_song_set_sequence(br_drum_song_t* song, const int* sequence, int length) {
    if (!song || !sequence || length < 0) {
        return BR_DRUM_ERROR_INVALID_PARAM;
    }
    
    if (length > BR_DRUM_SONG_MAX_SEQUENCE) {
        return BR_DRUM_ERROR_BUFFER_TOO_SMALL;
    }
    
    for (int i = 0; i < length; i++) {
        song->sequence[i] = sequence[i];
    }
    
    song->sequence_length = length;
    return BR_DRUM_SUCCESS;
}