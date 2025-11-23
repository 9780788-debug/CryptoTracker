cmake_minimum_required(VERSION 3.20)
project(CryptoTracker)

set(CMAKE_CXX_STANDARD 17)

include(FetchContent)

# --- 1. JSON ---
FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz)
FetchContent_MakeAvailable(json)

# --- 2. CPR ---
FetchContent_Declare(cpr GIT_REPOSITORY https://github.com/libcpr/cpr.git GIT_TAG 1.10.5)
FetchContent_MakeAvailable(cpr)

set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)

# --- 3. SFML 2.6.1 (Завантажуємо вручну, щоб не залежати від системної версії 3.0) ---
FetchContent_Declare(sfml GIT_REPOSITORY https://github.com/SFML/SFML.git GIT_TAG 2.6.1)
FetchContent_MakeAvailable(sfml)

add_executable(CryptoTracker main.cpp)

# Лінкуємо бібліотеки
target_link_libraries(CryptoTracker PRIVATE
        cpr::cpr
        nlohmann_json::nlohmann_json
        sfml-graphics sfml-window sfml-system
)