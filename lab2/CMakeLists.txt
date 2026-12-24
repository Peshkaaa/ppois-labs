cmake_minimum_required(VERSION 3.21)

project(HotelManagement LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
enable_testing()

add_executable(hotel
    src/main.cpp
    src/console_io.cpp
    src/console_core.cpp
    src/console_frontdesk.cpp
    src/console_services.cpp
    src/console_operations.cpp
)
target_include_directories(hotel PRIVATE include)

if(MSVC)
    target_compile_options(hotel PRIVATE /utf-8)
endif()

# Единый путь к исполняемому файлу для всех генераторов и конфигураций:
# build/bin/hotel (Linux/macOS) или build/bin/hotel.exe (Windows).
set_target_properties(hotel PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}/bin"
)

add_executable(hotel_tests tests/hotel_tests.cpp)
target_include_directories(hotel_tests PRIVATE include)

if(MSVC)
    target_compile_options(hotel_tests PRIVATE /utf-8)
endif()

set_target_properties(hotel_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}/bin"
)

add_test(NAME hotel_tests COMMAND hotel_tests)
