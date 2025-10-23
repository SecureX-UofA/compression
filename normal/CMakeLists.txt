cmake_minimum_required(VERSION 3.16)
project(ln_simulator)

# Set C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Performance flags
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -DNDEBUG -flto")
set(CMAKE_BUILD_TYPE Release)

# Find nlohmann/json
find_package(nlohmann_json REQUIRED)

# Create executable
add_executable(ln_simulator
    main.cpp
    network.cpp
    payment_generator.cpp
    metrics.cpp
)

# Link libraries
target_link_libraries(ln_simulator nlohmann_json::nlohmann_json)

# Include directories
target_include_directories(ln_simulator PRIVATE .)

# Additional performance optimizations
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(ln_simulator PRIVATE
        -Wall -Wextra -Wpedantic
        -ffast-math
        -funroll-loops
    )
endif()