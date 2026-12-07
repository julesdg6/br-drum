/**
 * BR-DRUM Compatibility Report System
 * 
 * Checks kit compatibility across platforms and reports issues explicitly.
 * Never silently discards instruments or truncates patterns.
 */

#ifndef BR_DRUM_COMPATIBILITY_REPORT_H
#define BR_DRUM_COMPATIBILITY_REPORT_H

#include <stdint.h>
#include <stddef.h>
#include "kit_format.h"
#include "parameter_metadata.h"

// ============================================================================
// Constants and Definitions
// ============================================================================

#define BR_DRUM_COMPAT_MAX_ISSUES 64
#define BR_DRUM_COMPAT_DESC_MAX_LEN 512
#define BR_DRUM_COMPAT_SUGGESTION_MAX_LEN 256

// Platform profiles (from engine.h)
#ifndef BR_DRUM_PROFILE_EMBEDDED
#define BR_DRUM_PROFILE_EMBEDDED 0   ///< FM-1: limited resources
#define BR_DRUM_PROFILE_NATIVE 1     ///< Linux/Zynthian: more resources
#endif

// Compatibility status levels
typedef enum {
    BR_DRUM_COMPAT_FULL = 0,         ///< Fully compatible
    BR_DRUM_COMPAT_WARNING = 1,      ///< Compatible with warnings
    BR_DRUM_COMPAT_ERROR = 2         ///< Not compatible (errors present)
} br_drum_compat_status_t;

// Issue severity levels
typedef enum {
    BR_DRUM_SEVERITY_INFO = 0,       ///< Informational note
    BR_DRUM_SEVERITY_WARNING = 1,    ///< Warning (may work but not optimal)
    BR_DRUM_SEVERITY_ERROR = 2       ///< Error (will not work correctly)
} br_drum_severity_t;

// Issue types
typedef enum {
    BR_DRUM_ISSUE_POLYPHONY = 0,     ///< Too many voices/instruments
    BR_DRUM_ISSUE_MISSING_SAMPLE = 1, ///< Referenced sample not found
    BR_DRUM_ISSUE_UNSUPPORTED_PARAM = 2, ///< Parameter not supported on target
    BR_DRUM_ISSUE_PATTERN_TRUNCATION = 3, ///< Pattern exceeds step limit
    BR_DRUM_ISSUE_MEMORY = 4,        ///< Memory usage exceeds limit
    BR_DRUM_ISSUE_ENGINE = 5         ///< Engine type not supported
} br_drum_issue_type_t;

// ============================================================================
// Data Structures
// ============================================================================

/**
 * Single compatibility issue
 */
typedef struct {
    br_drum_issue_type_t type;                    ///< Type of issue
    br_drum_severity_t severity;                  ///< Severity level
    char description[BR_DRUM_COMPAT_DESC_MAX_LEN]; ///< Human-readable description
    char suggestion[BR_DRUM_COMPAT_SUGGESTION_MAX_LEN]; ///< Suggested fix (if any)
    char instrument_id[BR_DRUM_KIT_INSTRUMENT_ID_MAX_LEN]; ///< Affected instrument (if specific)
} br_drum_compat_issue_t;

/**
 * Complete compatibility report
 */
typedef struct {
    int source_profile;                           ///< Source platform profile
    int dest_profile;                             ///< Destination platform profile
    
    br_drum_compat_status_t overall_status;       ///< Overall compatibility status
    
    int num_issues;                               ///< Number of issues found
    br_drum_compat_issue_t issues[BR_DRUM_COMPAT_MAX_ISSUES];
    
    int instruments_checked;                      ///< Total instruments checked
    int instruments_compatible;                   ///< Number of compatible instruments
} br_drum_compat_report_t;

// ============================================================================
// API Functions
// ============================================================================

/**
 * Create a new compatibility report
 * 
 * @param source_profile Source platform profile
 * @param dest_profile Destination platform profile
 * @return Report handle, or NULL on failure
 */
br_drum_compat_report_t* br_drum_compat_report_create(int source_profile, int dest_profile);

/**
 * Destroy a compatibility report
 * 
 * @param report Report to destroy
 */
void br_drum_compat_report_destroy(br_drum_compat_report_t* report);

/**
 * Check kit compatibility between profiles
 * 
 * Analyzes kit and generates detailed compatibility report.
 * Never modifies the kit - reporting only.
 * 
 * @param kit Kit to check
 * @param source_profile Source platform profile
 * @param dest_profile Destination platform profile
 * @return Report handle, or NULL on failure
 */
br_drum_compat_report_t* br_drum_compat_check_kit(const br_drum_kit_t* kit,
                                                    int source_profile,
                                                    int dest_profile);

/**
 * Check kit compatibility with parameter registry
 * 
 * Same as br_drum_compat_check_kit but also validates parameters against registry.
 * 
 * @param kit Kit to check
 * @param registry Parameter registry for validation
 * @param source_profile Source platform profile
 * @param dest_profile Destination platform profile
 * @return Report handle, or NULL on failure
 */
br_drum_compat_report_t* br_drum_compat_check_kit_with_registry(
    const br_drum_kit_t* kit,
    const br_drum_param_registry_t* registry,
    int source_profile,
    int dest_profile
);

/**
 * Check pattern compatibility
 * 
 * @param pattern Pattern to check (from sequencer/pattern.h)
 * @param source_profile Source platform profile
 * @param dest_profile Destination platform profile
 * @return Report handle, or NULL on failure
 */
br_drum_compat_report_t* br_drum_compat_check_pattern(const void* pattern,
                                                       int source_profile,
                                                       int dest_profile);

/**
 * Format compatibility report as human-readable text
 * 
 * @param report Report to format
 * @param buffer Output buffer
 * @param buffer_size Size of output buffer
 * @return Number of bytes written, or negative error code
 */
int br_drum_compat_format_report(const br_drum_compat_report_t* report,
                                  char* buffer,
                                  size_t buffer_size);

/**
 * Add an issue to the report
 * 
 * Internal function used by compatibility checking functions.
 * 
 * @param report Report to add to
 * @param type Issue type
 * @param severity Issue severity
 * @param description Issue description
 * @param suggestion Suggested fix (can be NULL)
 * @param instrument_id Affected instrument ID (can be NULL for general issues)
 * @return 0 on success, negative error code if report is full
 */
int br_drum_compat_add_issue(br_drum_compat_report_t* report,
                             br_drum_issue_type_t type,
                             br_drum_severity_t severity,
                             const char* description,
                             const char* suggestion,
                             const char* instrument_id);

/**
 * Get platform capability limits
 * 
 * Returns resource limits for a given platform profile.
 * 
 * @param profile Platform profile
 * @param max_voices Output: maximum simultaneous voices
 * @param max_instruments Output: maximum instruments in kit
 * @param max_steps Output: maximum pattern steps
 * @param max_samples Output: maximum samples loaded
 * @return 0 on success, negative error code on failure
 */
int br_drum_compat_get_platform_limits(int profile,
                                       int* max_voices,
                                       int* max_instruments,
                                       int* max_steps,
                                       int* max_samples);

#endif // BR_DRUM_COMPATIBILITY_REPORT_H