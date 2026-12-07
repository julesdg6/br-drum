/**
 * BR-DRUM Standalone Utility
 * 
 * Command-line drum machine for testing the core engine without a DAW.
 * Supports:
 * - WAV file rendering with patterns
 * - MIDI input (command-line or file)
 * - Simple step sequencer with BPM control
 * - Voice management visualization (debug mode)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <getopt.h>
#include <unistd.h>
#include <sys/time.h>

// Core engine headers
#include "../../core/engines/engine.h"

// Constants
#define SAMPLE_RATE 44100
#define MAX_PATTERN_STEPS 64
#define DEFAULT_BPM 120.0f
#define BLOCK_SIZE 64

// GM Drum Note Definitions
#define GM_BASS_DRUM_1 36
#define GM_ACOUSTIC_BASS_DRUM 35
#define GM_SIDE_STICK 37
#define GM_ACOUSTIC_SNARE 38
#define GM_ELECTRIC_SNARE 40
#define GM_CLOSED_HI_HAT 42
#define GM_OPEN_HI_HAT 46
#define GM_LOW_FLOOR_TOM 41
#define GM_HIGH_FLOOR_TOM 45
#define GM_LOW_TOM 43
#define GM_MID_TOM 47
#define GM_HIGH_TOM 48
#define GM_RIDE_CYMBAL 51
#define GM_CRASH_CYMBAL 49
#define GM_TAMBOURINE 54
#define GM_SPLASH_CYMBAL 55
#define GM_COWBELL 56
#define GM_HI_HAT_PEDAL 44

// Pattern step structure
typedef struct {
    int note;           // MIDI note number (0 = rest)
    float velocity;     // Velocity (0.0-1.0)
} pattern_step_t;

// Pattern structure
typedef struct {
    pattern_step_t steps[MAX_PATTERN_STEPS];
    int num_steps;
    int current_step;
    float bpm;
    int playing;
} pattern_t;

// WAV file header structure (44 bytes, PCM format)
typedef struct {
    char riff[4];           // "RIFF"
    uint32_t file_size;     // File size - 8
    char wave[4];           // "WAVE"
    char fmt[4];            // "fmt "
    uint32_t fmt_size;      // 16 for PCM
    uint16_t audio_format;  // 1 for PCM
    uint16_t num_channels;  // 1 for mono, 2 for stereo
    uint32_t sample_rate;   // Sample rate (44100)
    uint32_t byte_rate;     // sample_rate * num_channels * bits_per_sample / 8
    uint16_t block_align;   // num_channels * bits_per_sample / 8
    uint16_t bits_per_sample; // 16 for PCM
    char data[4];           // "data"
    uint32_t data_size;     // Data size in bytes
} wav_header_t;

// Global state
static br_drum_engine_t* g_engine = NULL;
static pattern_t g_pattern;
static int g_debug_mode = 0;
static float g_master_volume = 0.8f;

/**
 * Print usage information
 */
void print_usage(const char* prog_name) {
    printf("BR-DRUM Standalone Utility\n");
    printf("Usage: %s [OPTIONS]\n\n", prog_name);
    printf("Options:\n");
    printf("  --render <file.wav>     Render pattern to WAV file\n");
    printf("  --bpm <number>          Set BPM (default: 120)\n");
    printf("  --kit <name>            Load kit from assets/kits/<name>.json\n");
    printf("  --pattern <file>        Load pattern from JSON file\n");
    printf("  --midi-input            Enable MIDI input from stdin\n");
    printf("  --live                  Real-time mode (requires audio device)\n");
    printf("  --debug                 Show voice management visualization\n");
    printf("  --volume <0.0-1.0>      Set master volume (default: 0.8)\n");
    printf("  --help                  Show this help message\n\n");
    printf("Examples:\n");
    printf("  %s --render kick_pattern.wav --bpm 120\n", prog_name);
    printf("  %s --midi-input --live\n", prog_name);
    printf("  %s --render demo.wav --pattern basic_rock.json --debug\n", prog_name);
}

/**
 * Initialize pattern with default kick-snare-hihat pattern
 */
void init_default_pattern(pattern_t* pattern) {
    // Clear pattern
    memset(pattern, 0, sizeof(pattern_t));
    
    // Default 16-step pattern: kick on 1 and 9, snare on 5 and 13, hihat on every step
    pattern->num_steps = 16;
    pattern->bpm = DEFAULT_BPM;
    pattern->playing = 0;
    
    for (int i = 0; i < pattern->num_steps; i++) {
        pattern->steps[i].note = 0;  // Rest by default
        pattern->steps[i].velocity = 0.8f;
        
        if (i % 4 == 0) {
            pattern->steps[i].note = GM_BASS_DRUM_1;  // Kick on beats
        } else if (i % 8 == 4) {
            pattern->steps[i].note = GM_ACOUSTIC_SNARE;  // Snare on backbeat
        } else {
            pattern->steps[i].note = GM_CLOSED_HI_HAT;  // Hihat on every step
        }
    }
}

/**
 * Load kit from JSON file (placeholder for future implementation)
 */
int load_kit(const char* kit_name) {
    printf("Loading kit: %s\n", kit_name);
    // TODO: Implement JSON kit loading when core supports it
    // For now, use default synthesis engine
    return 0;
}

/**
 * Load pattern from JSON file (placeholder for future implementation)
 */
int load_pattern(const char* pattern_file) {
    printf("Loading pattern: %s\n", pattern_file);
    // TODO: Implement JSON pattern loading
    // For now, use default pattern
    return 0;
}

/**
 * Write WAV header to file
 */
int write_wav_header(FILE* file, uint32_t num_samples, int num_channels) {
    wav_header_t header;
    
    strcpy(header.riff, "RIFF");
    strcpy(header.wave, "WAVE");
    strcpy(header.fmt, "fmt ");
    strcpy(header.data, "data");
    
    header.audio_format = 1;  // PCM
    header.num_channels = num_channels;
    header.sample_rate = SAMPLE_RATE;
    header.bits_per_sample = 16;
    header.block_align = num_channels * (header.bits_per_sample / 8);
    header.byte_rate = header.sample_rate * header.block_align;
    
    header.fmt_size = 16;
    header.file_size = 36 + num_samples * header.block_align;
    header.data_size = num_samples * header.block_align;
    
    return fwrite(&header, sizeof(wav_header_t), 1, file) == 1;
}

/**
 * Render pattern to WAV file
 */
int render_pattern_to_wav(const char* filename, pattern_t* pattern) {
    FILE* file = fopen(filename, "wb");
    if (!file) {
        fprintf(stderr, "Error: Cannot open file %s for writing\n", filename);
        return -1;
    }
    
    // Calculate total samples needed
    float seconds_per_step = 60.0f / pattern->bpm / 4.0f;  // 16th notes
    int total_steps = pattern->num_steps;
    int samples_per_step = (int)(seconds_per_step * SAMPLE_RATE);
    int total_samples = total_steps * samples_per_step;
    
    printf("Rendering %d steps at %.1f BPM\n", total_steps, pattern->bpm);
    printf("Total samples: %d (%.2f seconds)\n", total_samples, 
           (float)total_samples / SAMPLE_RATE);
    
    // Write WAV header (placeholder - will update size later)
    if (!write_wav_header(file, total_samples, 1)) {
        fprintf(stderr, "Error: Failed to write WAV header\n");
        fclose(file);
        return -1;
    }
    
    // Allocate audio buffer
    float* audio_buffer = (float*)malloc(total_samples * sizeof(float));
    if (!audio_buffer) {
        fprintf(stderr, "Error: Cannot allocate audio buffer\n");
        fclose(file);
        return -1;
    }
    
    // Reset engine and render
    br_drum_engine_reset(g_engine);
    
    int sample_index = 0;
    for (int step = 0; step < total_steps; step++) {
        pattern_step_t* current_step = &pattern->steps[step];
        
        // Trigger note if not a rest
        if (current_step->note > 0) {
            br_drum_trigger_note(g_engine, current_step->note, current_step->velocity);
            printf("Step %d: Note %d, Velocity %.2f\n", 
                   step, current_step->note, current_step->velocity);
        }
        
        // Render audio for this step
        for (int i = 0; i < samples_per_step && sample_index < total_samples; i++) {
            float output_sample;
            float* outputs[1] = {&output_sample};
            br_drum_engine_process(g_engine, outputs, 1);
            audio_buffer[sample_index++] = output_sample * g_master_volume;
        }
    }
    
    // Write audio data
    int16_t* int_buffer = (int16_t*)malloc(total_samples * sizeof(int16_t));
    if (!int_buffer) {
        fprintf(stderr, "Error: Cannot allocate conversion buffer\n");
        free(audio_buffer);
        fclose(file);
        return -1;
    }
    
    // Convert float to 16-bit integer
    for (int i = 0; i < total_samples; i++) {
        float sample = audio_buffer[i];
        if (sample > 1.0f) sample = 1.0f;
        if (sample < -1.0f) sample = -1.0f;
        int_buffer[i] = (int16_t)(sample * 32767.0f);
    }
    
    // Write to file
    size_t written = fwrite(int_buffer, sizeof(int16_t), total_samples, file);
    if (written != (size_t)total_samples) {
        fprintf(stderr, "Error: Failed to write audio data\n");
        free(audio_buffer);
        free(int_buffer);
        fclose(file);
        return -1;
    }
    
    // Update WAV header with correct size
    fseek(file, 0, SEEK_SET);
    if (!write_wav_header(file, total_samples, 1)) {
        fprintf(stderr, "Warning: Failed to update WAV header\n");
    }
    
    free(audio_buffer);
    free(int_buffer);
    fclose(file);
    
    printf("Successfully wrote %s\n", filename);
    return 0;
}

/**
 * Process MIDI input from stdin (simple line-based protocol)
 */
void process_midi_input(pattern_t* pattern) {
    char line[256];
    printf("MIDI input mode - enter commands:\n");
    printf("  <note> <velocity>  - Trigger note (e.g., '36 1.0' for kick)\n");
    printf("  play               - Start pattern playback\n");
    printf("  stop               - Stop pattern playback\n");
    printf("  quit               - Exit\n");
    
    while (fgets(line, sizeof(line), stdin)) {
        if (strncmp(line, "quit", 4) == 0) {
            break;
        } else if (strncmp(line, "play", 4) == 0) {
            pattern->playing = 1;
            printf("Pattern playback started\n");
        } else if (strncmp(line, "stop", 4) == 0) {
            pattern->playing = 0;
            printf("Pattern playback stopped\n");
        } else {
            int note;
            float velocity;
            if (sscanf(line, "%d %f", &note, &velocity) == 2) {
                br_drum_trigger_note(g_engine, note, velocity);
                printf("Triggered note %d with velocity %.2f\n", note, velocity);
            }
        }
    }
}

/**
 * Real-time mode with audio output (placeholder - requires ALSA/JACK)
 */
int run_live_mode(pattern_t* pattern) {
    printf("Live mode not yet implemented - requires ALSA or JACK\n");
    printf("Falling back to pattern rendering mode\n");
    
    // For now, just render a short demo
    char temp_filename[] = "/tmp/br-drum-live-demo.wav";
    return render_pattern_to_wav(temp_filename, pattern);
}

/**
 * Debug visualization of voice management
 */
void visualize_voices(br_drum_engine_t* engine) {
    printf("\n=== Voice Management ===\n");
    printf("Active voices: %d/%d\n", 
           br_drum_engine_get_active_voice_count(engine), BR_DRUM_NUM_VOICES);
    
    for (int i = 0; i < BR_DRUM_NUM_VOICES; i++) {
        br_drum_voice_t* voice = &engine->voice_pool[i];
        if (voice->active) {
            printf("Voice %2d: Note %3d, Vel %.2f, Env Stage %d, Level %d\n",
                   i, voice->midi_note, voice->velocity, 
                   voice->envelope_stage, voice->envelope_level);
        }
    }
    printf("========================\n\n");
}

/**
 * Main entry point
 */
int main(int argc, char* argv[]) {
    const char* render_file = NULL;
    const char* kit_name = NULL;
    const char* pattern_file = NULL;
    float bpm = DEFAULT_BPM;
    int midi_input = 0;
    int live_mode = 0;
    int show_help = 0;
    
    // Parse command-line arguments
    static struct option long_options[] = {
        {"render", required_argument, 0, 'r'},
        {"bpm", required_argument, 0, 'b'},
        {"kit", required_argument, 0, 'k'},
        {"pattern", required_argument, 0, 'p'},
        {"midi-input", no_argument, 0, 'm'},
        {"live", no_argument, 0, 'l'},
        {"debug", no_argument, 0, 'd'},
        {"volume", required_argument, 0, 'v'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };
    
    int option_index = 0;
    int c;
    
    while ((c = getopt_long(argc, argv, "r:b:k:p:mldv:h", long_options, &option_index)) != -1) {
        switch (c) {
            case 'r':
                render_file = optarg;
                break;
            case 'b':
                bpm = atof(optarg);
                if (bpm <= 0 || bpm > 300) {
                    fprintf(stderr, "Error: BPM must be between 1 and 300\n");
                    return 1;
                }
                break;
            case 'k':
                kit_name = optarg;
                break;
            case 'p':
                pattern_file = optarg;
                break;
            case 'm':
                midi_input = 1;
                break;
            case 'l':
                live_mode = 1;
                break;
            case 'd':
                g_debug_mode = 1;
                break;
            case 'v':
                g_master_volume = atof(optarg);
                if (g_master_volume < 0.0f || g_master_volume > 1.0f) {
                    fprintf(stderr, "Error: Volume must be between 0.0 and 1.0\n");
                    return 1;
                }
                break;
            case 'h':
                show_help = 1;
                break;
            default:
                show_help = 1;
                break;
        }
    }
    
    if (show_help) {
        print_usage(argv[0]);
        return 0;
    }
    
    // Initialize engine
    g_engine = br_drum_engine_create();
    if (!g_engine) {
        fprintf(stderr, "Error: Failed to create drum engine\n");
        return 1;
    }
    
    br_drum_engine_set_profile(g_engine, BR_DRUM_PROFILE_NATIVE);
    
    // Initialize pattern
    init_default_pattern(&g_pattern);
    g_pattern.bpm = bpm;
    
    // Load kit if specified
    if (kit_name) {
        load_kit(kit_name);
    }
    
    // Load pattern if specified
    if (pattern_file) {
        load_pattern(pattern_file);
    }
    
    printf("BR-DRUM Standalone Utility\n");
    printf("Sample Rate: %d Hz\n", SAMPLE_RATE);
    printf("BPM: %.1f\n", bpm);
    printf("Master Volume: %.2f\n", g_master_volume);
    if (g_debug_mode) {
        printf("Debug mode: ENABLED\n");
    }
    printf("\n");
    
    // Execute based on mode
    int result = 0;
    
    if (render_file) {
        result = render_pattern_to_wav(render_file, &g_pattern);
    } else if (live_mode) {
        result = run_live_mode(&g_pattern);
    } else if (midi_input) {
        process_midi_input(&g_pattern);
    } else {
        // Default: show help
        print_usage(argv[0]);
    }
    
    // Debug visualization if enabled
    if (g_debug_mode && g_engine) {
        visualize_voices(g_engine);
    }
    
    // Cleanup
    br_drum_engine_destroy(g_engine);
    
    return result;
}
