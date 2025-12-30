cmake_minimum_required(VERSION 3.16)
project(PianoEditor CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# SFML configuration
find_package(SFML 2.6 COMPONENTS graphics audio window system REQUIRED)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/third_party/midifile/include)

# Add source files
set(SOURCES
    main.cpp
    piano_core.hpp
    waterfall_renderer.hpp
)

# Add midifile library
add_subdirectory(third_party/midifile)

# Create executable
add_executable(PianoEditor ${SOURCES})

# Link libraries
target_link_libraries(PianoEditor
    PRIVATE
    sfml-graphics
    sfml-audio
    sfml-window
    sfml-system
    midifile
)

# Rust integration for audio engine
find_program(CARGO cargo)

if(CARGO)
    message(STATUS "Rust toolchain found, integrating audio_engine")
    
    # Build Rust library
    add_custom_command(
        OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/libaudio_engine.a
        COMMAND ${CARGO} build --manifest-path ${CMAKE_CURRENT_SOURCE_DIR}/Cargo.toml --release
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
    
    add_custom_target(build_rust ALL DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/libaudio_engine.a)
    add_dependencies(PianoEditor build_rust)
    
    # Link Rust library
    target_link_libraries(PianoEditor PRIVATE 
        ${CMAKE_CURRENT_BINARY_DIR}/target/release/libaudio_engine.a
    )
else()
    message(WARNING "Rust toolchain not found, building C++ version only")
endif()

# Platform-specific settings
if(WIN32)
    target_link_libraries(PianoEditor PRIVATE ws2_32)
elseif(UNIX AND NOT APPLE)
    target_link_libraries(PianoEditor PRIVATE pthread)
elseif(APPLE)
    target_link_libraries(PianoEditor PRIVATE -framework CoreAudio)
endif()

# Optimization flags
if(MSVC)
    target_compile_options(PianoEditor PRIVATE /O2 /arch:AVX2)
else()
    target_compile_options(PianoEditor PRIVATE -O3 -march=native)
endif()

# Output directory
set_target_properties(PianoEditor PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

message(STATUS "PianoEditor build configured successfully")
