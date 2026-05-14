cmake_minimum_required(VERSION 3.16)
project(fmcg_intel
    VERSION 1.0.0
    DESCRIPTION "FMCG Intelligence Platform — demand forecasting, pricing & analytics"
    LANGUAGES CXX
)

# ─── C++ Standard ────────────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ─── Compiler Flags ──────────────────────────────────────────────────────────
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2 -march=native")
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# ─── Output Directories ─────────────────────────────────────────────────────
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# ─── Find Dependencies ──────────────────────────────────────────────────────

# nlohmann/json — header-only JSON library
find_package(nlohmann_json REQUIRED)

# Eigen3 — linear algebra
find_package(Eigen3 3.3 REQUIRED NO_MODULE)

# XGBoost gradient boosting
find_package(xgboost REQUIRED)
if(TARGET xgboost::xgboost)
    set(FMCG_XGBOOST_TARGET xgboost::xgboost)
elseif(TARGET XGBoost::xgboost)
    set(FMCG_XGBOOST_TARGET XGBoost::xgboost)
elseif(TARGET xgboost)
    set(FMCG_XGBOOST_TARGET xgboost)
else()
    message(FATAL_ERROR "Found xgboost package, but no known CMake target was exported")
endif()

# ONNX Runtime inference
find_package(onnxruntime REQUIRED)
if(TARGET onnxruntime::onnxruntime)
    set(FMCG_ONNXRUNTIME_TARGET onnxruntime::onnxruntime)
elseif(TARGET ONNXRuntime::onnxruntime)
    set(FMCG_ONNXRUNTIME_TARGET ONNXRuntime::onnxruntime)
elseif(TARGET onnxruntime)
    set(FMCG_ONNXRUNTIME_TARGET onnxruntime)
else()
    message(FATAL_ERROR "Found onnxruntime package, but no known CMake target was exported")
endif()

# dlib — machine learning toolkit
find_package(dlib REQUIRED)

# libcurl — HTTP client
find_package(CURL REQUIRED)

# SQLite3
find_package(SQLite3 REQUIRED)

# ICU — Unicode normalization and text processing
find_package(ICU REQUIRED COMPONENTS uc i18n)

# cpp-httplib — header-only HTTP server/client
# cpp-httplib is header-only; we look for a CMake config first,
# then fall back to a manual include path.
find_package(httplib QUIET)
if(NOT httplib_FOUND)
    # Fallback: expect HTTPLIB_INCLUDE_DIR to be set or httplib.h on the
    # default include path.
    message(STATUS "httplib CMake config not found — using header-only fallback")
    if(DEFINED HTTPLIB_INCLUDE_DIR)
        include_directories(${HTTPLIB_INCLUDE_DIR})
    endif()
endif()

# ─── Shared Library: fmcg_core ───────────────────────────────────────────────
file(GLOB_RECURSE CORE_SOURCES
    ${CMAKE_SOURCE_DIR}/src/*.cpp
)

add_library(fmcg_core SHARED ${CORE_SOURCES})

target_include_directories(fmcg_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(fmcg_core
    PUBLIC
        nlohmann_json::nlohmann_json
        Eigen3::Eigen
        ${FMCG_XGBOOST_TARGET}
        ${FMCG_ONNXRUNTIME_TARGET}
        dlib::dlib
        CURL::libcurl
        SQLite::SQLite3
        ICU::uc
        ICU::i18n
)

if(httplib_FOUND)
    target_link_libraries(fmcg_core PUBLIC httplib::httplib)
endif()

# Ensure the shared library is named fmcg_core.so (Linux) / fmcg_core.dll (Win)
set_target_properties(fmcg_core PROPERTIES
    OUTPUT_NAME fmcg_core
    VERSION     ${PROJECT_VERSION}
    SOVERSION   1
)

# ─── Executable: fmcg_server ─────────────────────────────────────────────────
file(GLOB_RECURSE API_SOURCES
    ${CMAKE_SOURCE_DIR}/api/*.cpp
)

add_executable(fmcg_server ${API_SOURCES})

target_include_directories(fmcg_server
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(fmcg_server
    PRIVATE
        fmcg_core
        nlohmann_json::nlohmann_json
        CURL::libcurl
)

if(httplib_FOUND)
    target_link_libraries(fmcg_server PRIVATE httplib::httplib)
endif()

# ─── Tests (Google Test) ─────────────────────────────────────────────────────
option(BUILD_TESTS "Build unit tests" ON)

if(BUILD_TESTS)
    enable_testing()
    find_package(GTest REQUIRED)
    include(GoogleTest)

    file(GLOB_RECURSE TEST_SOURCES
        ${CMAKE_SOURCE_DIR}/tests/*.cpp
    )

    add_executable(fmcg_tests ${TEST_SOURCES})

    target_include_directories(fmcg_tests
        PRIVATE
            ${CMAKE_SOURCE_DIR}/include
    )

    target_link_libraries(fmcg_tests
        PRIVATE
            fmcg_core
            GTest::gtest
            GTest::gtest_main
    )

    gtest_discover_tests(fmcg_tests)
endif()

# ─── Install Rules ───────────────────────────────────────────────────────────
install(TARGETS fmcg_core fmcg_server
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/ DESTINATION include)
