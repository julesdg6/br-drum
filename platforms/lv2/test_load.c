#include <lv2/core/lv2.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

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
    
    if (!descriptor_func) {
        fprintf(stderr, "Failed to find lv2_descriptor: %s\n", dlerror());
        dlclose(handle);
        return 1;
    }
    
    const LV2_Descriptor* desc = descriptor_func(0);
    if (!desc) {
        fprintf(stderr, "Plugin returned NULL descriptor\n");
        dlclose(handle);
        return 1;
    }
    
    printf("✓ Plugin loaded successfully\n");
    printf("  URI: %s\n", desc->URI);
    printf("  Instantiate: %p\n", (void*)desc->instantiate);
    printf("  Run: %p\n", (void*)desc->run);
    printf("  Cleanup: %p\n", (void*)desc->cleanup);
    
    // Test instantiation
    const LV2_Feature* features[] = {
        {NULL, NULL}  // Empty feature list (just terminator)
    };
    
    LV2_Handle instance = desc->instantiate(desc, 44100.0, ".", features);
    if (!instance) {
        fprintf(stderr, "Failed to instantiate plugin\n");
        dlclose(handle);
        return 1;
    }
    
    printf("✓ Plugin instantiated successfully\n");
    
    desc->cleanup(instance);
    dlclose(handle);
    
    printf("✓ All tests passed\n");
    return 0;
}
