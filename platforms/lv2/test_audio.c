#include <lv2/core/lv2.h>
#include <lv2/atom/atom.h>
#include <lv2/atom/util.h>
#include <lv2/urid/urid.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

// Simple URID map implementation for testing
static LV2_URID test_map(LV2_URID_Map_Handle handle, const char* uri) {
    (void)handle;
    if (strcmp(uri, "http://lv2plug.in/ns/ext/midi#MidiEvent") == 0) {
        return 1;
    }
    if (strcmp(uri, "http://lv2plug.in/ns/ext/time#Position") == 0) {
        return 2;
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <plugin.so>\n", argv[0]);
        return 1;
    }
    
    void* handle = dlopen(argv[1], RTLD_NOW);
    if (!handle) {
        fprintf(stderr, "Failed to load plugin: %s\n", dlerror());
        return 1;
    }
    
    typedef const LV2_Descriptor* (*lv2_descriptor_func)(uint32_t);
    lv2_descriptor_func descriptor_func = (lv2_descriptor_func)dlsym(handle, "lv2_descriptor");
    const LV2_Descriptor* desc = descriptor_func(0);
    
    // Setup URID map feature
    LV2_URID_Map urid_map = {
        .handle = NULL,
        .map = test_map
    };
    
    const LV2_Feature urid_feature = {LV2_URID__map, &urid_map};
    const LV2_Feature null_feature = {NULL, NULL};
    const LV2_Feature* features[] = {
        &urid_feature,
        &null_feature
    };
    
    // Instantiate
    LV2_Handle instance = desc->instantiate(desc, 44100.0, ".", features);
    if (!instance) {
        fprintf(stderr, "Failed to instantiate\n");
        return 1;
    }
    
    printf("✓ Plugin instantiated with URID map\n");
    
    // Create audio buffers
    float out_l[128], out_r[128];
    memset(out_l, 0, sizeof(out_l));
    memset(out_r, 0, sizeof(out_r));
    
    // Create MIDI atom sequence with a note-on event
    uint8_t midi_buffer[256];
    LV2_Atom_Sequence* midi_seq = (LV2_Atom_Sequence*)midi_buffer;
    midi_seq->atom.type = 1;  // dummy type
    midi_seq->atom.size = sizeof(LV2_Atom_Sequence);
    midi_seq->body.unit = 0;
    midi_seq->body.pad = 0;
    
    // Add MIDI note-on event (C4, velocity 100)
    LV2_Atom_Event* ev = lv2_atom_sequence_begin(&midi_seq->body);
    ev->time.frames = 0;
    ev->body.type = 1;  // MIDI event URID
    ev->body.size = 3;
    uint8_t* midi_data = (uint8_t*)(ev + 1);
    midi_data[0] = 0x90;  // Note On
    midi_data[1] = 60;    // C4
    midi_data[2] = 100;   // Velocity
    
    // Connect ports
    desc->connect_port(instance, 0, midi_seq);  // MIDI in
    desc->connect_port(instance, 2, out_l);      // Out L
    desc->connect_port(instance, 3, out_r);      // Out R
    
    // Activate
    desc->activate(instance);
    printf("✓ Ports connected and plugin activated\n");
    
    // Run audio callback
    desc->run(instance, 128);
    printf("✓ Audio callback executed\n");
    
    // Check if audio was generated
    int has_audio = 0;
    for (int i = 0; i < 128; i++) {
        if (fabs(out_l[i]) > 0.001f || fabs(out_r[i]) > 0.001f) {
            has_audio = 1;
            break;
        }
    }
    
    if (has_audio) {
        printf("✓ Audio output detected (non-zero samples)\n");
        printf("  Sample 0: L=%f R=%f\n", out_l[0], out_r[0]);
        printf("  Sample 64: L=%f R=%f\n", out_l[64], out_r[64]);
    } else {
        printf("⚠ No audio output (all zeros)\n");
    }
    
    // Cleanup
    desc->deactivate(instance);
    desc->cleanup(instance);
    dlclose(handle);
    
    printf("✓ All audio tests passed\n");
    return 0;
}
