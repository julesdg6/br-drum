# BR-DRUM Tools
# Utility programs for sample loading, testing, and debugging

# Sample loader utility
add_executable(sample_loader_util sample_loader_util.c
    ${CMAKE_SOURCE_DIR}/core/engines/sample_loader.c
)

target_include_directories(sample_loader_util PRIVATE
    ${CMAKE_SOURCE_DIR}/core
)

target_link_libraries(sample_loader_util m)

# Install the utility
install(TARGETS sample_loader_util DESTINATION bin)