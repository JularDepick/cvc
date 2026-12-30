cmake_minimum_required(VERSION 3.15)
project(cvc VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(cvc src/cvc.cpp)
target_link_libraries(cvc PRIVATE advapi32)

# Windows-specific
if(WIN32)
    target_compile_definitions(cvc PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# Install
install(TARGETS cvc DESTINATION bin)
