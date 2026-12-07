/**
 * BR-DRUM Compatibility Report Implementation
 */

#include "compatibility_report.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// ============================================================================
// Report Management
// ============================================================================

br_drum_compat_report_t* br_drum_compat_report_create(int source_profile, int dest_profile) {
    br_drum_compat_report_t* report = (br_drum_compat_report_t*)calloc(1, sizeof(br_drum_compat_report_t));
    if (!report) {
        return NULL;
    }
    
    report->source_profile = source_profile;
    report->dest_profile = dest_profile;
    report->overall_status = BR_DRUM_COMPAT_FULL;
    report->num_issues = 0;
    report->instruments_checked = 0;
    report->instruments_compatible = 0;
    
    return report;
}

void br_drum_compat_report_destroy(br_drum_compat_report_t* report) {
    if (report) {
        free(report);
    }
}

int br_drum_compat_add_issue(br_drum_compat_report_t* report,
                             br_drum_issue_type_t type,
                             br_drum_severity_t severity,
                             const char* description,
                             const char* suggestion,
                             const char* instrument_id) {
    if (!report || !description) {
        return BR_DRUM_ERROR_INVALID_PARAM;
    }
    
    if (report->num_issues >= BR_DRUM_COMPAT_MAX_ISSUES) {
        return BR_DRUM_ERROR_BUFFER_TOO_SMALL;
    }
    
    br_drum_compat_issue_t* issue = &report->issues[report->num_issues];
    issue->type = type;
    issue->severity = severity;
    
    strncpy(issue->description, description, BR_DRUM_COMPAT_DESC_MAX_LEN - 1);
    issue->description[BR_DRUM_COMPAT_DESC_MAX_LEN - 1] = '\0';
    
    if (suggestion) {
        strncpy(issue->suggestion, suggestion, BR_DRUM_COMPAT_SUGGESTION_MAX_LEN - 1);
        issue->suggestion[BR_DRUM_COMPAT_SUGGESTION_MAX_LEN - 1] = '\0';
    } else {
        issue->suggestion[0] = '\0';
    }
    
    if (instrument_id) {
        strncpy(issue->instrument_id, instrument_id, BR_DRUM_KIT_INSTRUMENT_ID_MAX_LEN - 1);
        issue->instrument_id[BR_DRUM_KIT_INSTRUMENT_ID_MAX_LEN - 1] = '\0';
    } else {
        issue->instrument_id[0] = '\0';
    }
    
    report->num_issues++;
    
    // Update overall status based on severity
    if (severity == BR_DRUM_SEVERITY_ERROR) {
        report->overall_status = BR_DRUM_COMPAT_ERROR;
    } else if (severity == BR_DRUM_SEVERITY_WARNING && 
               report->overall_status == BR_DRUM_COMPAT_FULL) {
        report->overall_status = BR_DRUM_COMPAT_WARNING;
    }
    
    return BR_DRUM_SUCCESS;
}

// ============================================================================
// Platform Limits
// ============================================================================

int br_drum_compat_get_platform_limits(int profile,
                                       int* max_voices,
                                       int* max_instruments,
                                       int* max_steps,
                                       int* max_samples) {
    switch (profile) {
        case BR_DRUM_PROFILE_EMBEDDED:
            // FM-1 constraints (estimated based on typical embedded systems)
            if (max_voices) *max_voices = 8;
            if (max_instruments) *max_instruments = 12;
            if (max_steps) *max_steps = 32;
            if (max_samples) *max_samples = 16;
            break;
            
        case BR_DRUM_PROFILE_NATIVE:
            // Linux/Zynthian - more generous limits
            if (max_voices) *max_voices = 32;
            if (max_instruments) *max_instruments = 32;
            if (max_steps) *max_steps = 64;
            if (max_samples) *max_samples = 64;
            break;
            
        default:
            return BR_DRUM_ERROR_INVALID_PARAM;
    }
    
    return BR_DRUM_SUCCESS;
}

// ============================================================================
// Compatibility Checking
// ============================================================================

br_drum_compat_report_t* br_drum_compat_check_kit(const br_drum_kit_t* kit,
                                                    int source_profile,
                                                    int dest_profile) {
    if (!kit) {
        return NULL;
    }
    
    br_drum_compat_report_t* report = br_drum_compat_report_create(source_profile, dest_profile);
    if (!report) {
        return NULL;
    }
    
    report->instruments_checked = kit->num_instruments;
    
    // Get platform limits for destination
    int max_voices, max_instruments, max_steps, max_samples;
    br_drum_compat_get_platform_limits(dest_profile, &max_voices, &max_instruments, 
                                       &max_steps, &max_samples);
    
    // Check instrument count
    if (kit->num_instruments > max_instruments) {
        char desc[BR_DRUM_COMPAT_DESC_MAX_LEN];
        snprintf(desc, sizeof(desc),
                "Kit contains %d instruments (polyphony limit), but destination platform supports only %d voices. "
                "Excess instruments will not be available.",
                kit->num_instruments, max_instruments);
        
        br_drum_compat_add_issue(report, BR_DRUM_ISSUE_POLYPHONY, BR_DRUM_SEVERITY_WARNING,
                                desc, 
                                "Remove excess instruments or use a platform with higher capacity.",
                                NULL);
    }
    
    // Check each instrument for compatibility
    for (int i = 0; i < kit->num_instruments; i++) {
        const br_drum_instrument_def_t* inst = &kit->instruments[i];
        int instrument_compatible = 1;
        
        // Check if engine type is supported on destination
        // For now, all engines are considered compatible - this would be expanded
        // with a real engine capability matrix in production
        (void)inst;  // Suppress unused variable warning for now
        
        // Check sample references (only if sample_id is set and non-empty)
        if (inst->sample_id[0] != '\0') {
            const br_drum_sample_ref_t* samp = br_drum_kit_find_sample(kit, inst->sample_id);
            if (!samp) {
                char desc[BR_DRUM_COMPAT_DESC_MAX_LEN];
                snprintf(desc, sizeof(desc),
                        "Instrument '%s' references sample '%s' which is not found in the kit.",
                        inst->name, inst->sample_id);
                
                br_drum_compat_add_issue(report, BR_DRUM_ISSUE_MISSING_SAMPLE, BR_DRUM_SEVERITY_ERROR,
                                        desc,
                                        "Add the missing sample reference or remove the instrument.",
                                        inst->id);
                instrument_compatible = 0;
            }
        }
        
        if (instrument_compatible) {
            report->instruments_compatible++;
        }
    }
    
    // Check sample count
    if (kit->num_samples > max_samples) {
        char desc[BR_DRUM_COMPAT_DESC_MAX_LEN];
        snprintf(desc, sizeof(desc),
                "Kit references %d samples, but destination platform supports only %d.",
                kit->num_samples, max_samples);
        
        br_drum_compat_add_issue(report, BR_DRUM_ISSUE_MEMORY, BR_DRUM_SEVERITY_WARNING,
                                desc,
                                "Reduce sample count or use compression for embedded deployment.",
                                NULL);
    }
    
    return report;
}

br_drum_compat_report_t* br_drum_compat_check_kit_with_registry(
    const br_drum_kit_t* kit,
    const br_drum_param_registry_t* registry,
    int source_profile,
    int dest_profile
) {
    // First do basic compatibility check
    br_drum_compat_report_t* report = br_drum_compat_check_kit(kit, source_profile, dest_profile);
    if (!report) {
        return NULL;
    }
    
    // Then check parameters against registry
    for (int i = 0; i < kit->num_instruments; i++) {
        const br_drum_instrument_def_t* inst = &kit->instruments[i];
        
        for (int j = 0; j < inst->num_params; j++) {
            const br_drum_param_value_t* param = &inst->params[j];
            
            const br_drum_param_def_t* param_def = 
                br_drum_param_registry_find_by_id(registry, param->param_id);
            
            if (!param_def) {
                char desc[BR_DRUM_COMPAT_DESC_MAX_LEN];
                snprintf(desc, sizeof(desc),
                        "Instrument '%s' uses unknown parameter '%s'.",
                        inst->name, param->param_id);
                
                br_drum_compat_add_issue(report, BR_DRUM_ISSUE_UNSUPPORTED_PARAM, 
                                        BR_DRUM_SEVERITY_WARNING,
                                        desc,
                                        "Parameter may be from a newer version or custom extension.",
                                        inst->id);
            } else {
                // Check if parameter is applicable to destination engines
                uint32_t dest_engine_mask = 0;
                if (dest_profile == BR_DRUM_PROFILE_EMBEDDED) {
                    dest_engine_mask = BR_DRUM_ENGINE_ANALOGUE | BR_DRUM_ENGINE_TR808 | 
                                     BR_DRUM_ENGINE_TR909;
                } else {
                    dest_engine_mask = 0xFFFFFFFF; // Native supports all
                }
                
                if (!br_drum_param_is_applicable(param_def, dest_engine_mask)) {
                    char desc[BR_DRUM_COMPAT_DESC_MAX_LEN];
                    snprintf(desc, sizeof(desc),
                            "Parameter '%s' is not applicable to engines supported on destination platform.",
                            param->param_id);
                    
                    br_drum_compat_add_issue(report, BR_DRUM_ISSUE_UNSUPPORTED_PARAM, 
                                            BR_DRUM_SEVERITY_WARNING,
                                            desc,
                                            "This parameter may be ignored on the destination platform.",
                                            inst->id);
                }
            }
        }
    }
    
    return report;
}

br_drum_compat_report_t* br_drum_compat_check_pattern(const void* pattern,
                                                       int source_profile,
                                                       int dest_profile) {
    // Create a minimal report for pattern checking
    br_drum_compat_report_t* report = br_drum_compat_report_create(source_profile, dest_profile);
    if (!report) {
        return NULL;
    }
    
    // Get platform limits
    int max_voices, max_instruments, max_steps, max_samples;
    br_drum_compat_get_platform_limits(dest_profile, &max_voices, &max_instruments, 
                                       &max_steps, &max_samples);
    
    // For now, just check if pattern exists
    // Full implementation would analyze the actual pattern structure
    if (!pattern) {
        br_drum_compat_add_issue(report, BR_DRUM_ISSUE_PATTERN_TRUNCATION, 
                                BR_DRUM_SEVERITY_ERROR,
                                "Pattern is NULL.",
                                NULL,
                                NULL);
    }
    
    return report;
}

// ============================================================================
// Report Formatting
// ============================================================================

int br_drum_compat_format_report(const br_drum_compat_report_t* report,
                                  char* buffer,
                                  size_t buffer_size) {
    if (!report || !buffer || buffer_size < 512) {
        return BR_DRUM_ERROR_INVALID_PARAM;
    }
    
    int offset = 0;
    
    // Header
    offset += snprintf(buffer + offset, buffer_size - offset,
        "=== BR-DRUM Compatibility Report ===\n\n"
        "Source Profile: %s\n"
        "Destination Profile: %s\n"
        "Overall Status: %s\n\n",
        report->source_profile == BR_DRUM_PROFILE_NATIVE ? "Native (Linux/Zynthian)" : "Embedded (FM-1)",
        report->dest_profile == BR_DRUM_PROFILE_NATIVE ? "Native (Linux/Zynthian)" : "Embedded (FM-1)",
        report->overall_status == BR_DRUM_COMPAT_FULL ? "FULLY COMPATIBLE" :
        report->overall_status == BR_DRUM_COMPAT_WARNING ? "COMPATIBLE WITH WARNINGS" :
        "NOT COMPATIBLE"
    );
    
    // Summary
    offset += snprintf(buffer + offset, buffer_size - offset,
        "Instruments Checked: %d\n"
        "Instruments Compatible: %d\n"
        "Total Issues Found: %d\n\n",
        report->instruments_checked,
        report->instruments_compatible,
        report->num_issues
    );
    
    // Issues
    if (report->num_issues > 0) {
        offset += snprintf(buffer + offset, buffer_size - offset,
            "--- Issues ---\n\n"
        );
        
        for (int i = 0; i < report->num_issues; i++) {
            const br_drum_compat_issue_t* issue = &report->issues[i];
            
            const char* severity_str = 
                issue->severity == BR_DRUM_SEVERITY_INFO ? "INFO" :
                issue->severity == BR_DRUM_SEVERITY_WARNING ? "WARNING" :
                "ERROR";
            
            offset += snprintf(buffer + offset, buffer_size - offset,
                "[%s] ",
                severity_str
            );
            
            if (strlen(issue->instrument_id) > 0) {
                offset += snprintf(buffer + offset, buffer_size - offset,
                    "(%s) ",
                    issue->instrument_id
                );
            }
            
            offset += snprintf(buffer + offset, buffer_size - offset,
                "%s\n",
                issue->description
            );
            
            if (strlen(issue->suggestion) > 0) {
                offset += snprintf(buffer + offset, buffer_size - offset,
                    "  Suggestion: %s\n",
                    issue->suggestion
                );
            }
            
            offset += snprintf(buffer + offset, buffer_size - offset, "\n");
        }
    } else {
        offset += snprintf(buffer + offset, buffer_size - offset,
            "No compatibility issues found.\n"
        );
    }
    
    return offset;
}