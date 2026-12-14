cmake_minimum_required(VERSION 3.21)

if(POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif()

project(ParakeetASR VERSION 1.0.0 LANGUAGES C CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR AND CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_SOURCE_DIR}/.dist/install"
        CACHE PATH "Installation directory" FORCE)
endif()

include(FetchContent)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(GGML_CUDA "Build GGML with the CUDA backend" OFF)
option(GGML_VULKAN "Build GGML with the Vulkan backend" OFF)
option(GGML_METAL "Build GGML with the Metal backend" OFF)
option(GGML_BUILD_TESTS "Build GGML tests" OFF)

if(NOT TARGET ggml::ggml)
    FetchContent_Declare(ggml
        GIT_REPOSITORY https://github.com/ggml-org/ggml.git
        GIT_TAG v1.2.0
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(ggml)
endif()

if(NOT DEFINED ggml_SOURCE_DIR)
    message(FATAL_ERROR "Parakeet ASR requires GGML source headers; provide GGML through FetchContent.")
endif()

if(NOT TARGET core::logger)
    FetchContent_Declare(logger
        GIT_REPOSITORY https://github.com/Strg-Alt-Entf-0x00/core-logger.git
        GIT_TAG b48fdaafd83ea5623e4d092ae9955388cd355d78
    )
    FetchContent_MakeAvailable(logger)
endif()

add_library(parakeet-asr STATIC
    src/parakeet.cpp
    src/core/audio_resample.cpp
    src/core/gguf_loader.cpp
    src/core/mel.cpp
    src/core/kaldi_fbank.cpp
)
add_library(Parakeet::ASR ALIAS parakeet-asr)

target_compile_features(parakeet-asr PUBLIC cxx_std_20)
set_target_properties(parakeet-asr PROPERTIES
    EXPORT_NAME ASR
    POSITION_INDEPENDENT_CODE ON
)

target_include_directories(parakeet-asr
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${ggml_SOURCE_DIR}/src
        ${ggml_BINARY_DIR}/src
        ${ggml_BINARY_DIR}/include
        ${logger_SOURCE_DIR}/include
)

target_link_libraries(parakeet-asr
    PUBLIC ggml::ggml
    PRIVATE core::logger
)
add_library(parakeet-converter STATIC
    src/source_inspector.cpp
    src/converter.cpp
)
add_library(Parakeet::Converter ALIAS parakeet-converter)
target_compile_features(parakeet-converter PUBLIC cxx_std_20)
set_target_properties(parakeet-converter PROPERTIES
    EXPORT_NAME Converter
    POSITION_INDEPENDENT_CODE ON
)
target_include_directories(parakeet-converter
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${ggml_SOURCE_DIR}/src
        ${ggml_BINARY_DIR}/src
        ${ggml_BINARY_DIR}/include
)
target_link_libraries(parakeet-converter PUBLIC ggml::ggml)
if(WIN32)
    target_link_libraries(parakeet-converter PRIVATE bcrypt)
endif()

add_executable(parakeet-convert src/parakeet_convert.cpp)
target_link_libraries(parakeet-convert PRIVATE Parakeet::Converter)
install(TARGETS parakeet-convert
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(MSVC)
    target_compile_options(parakeet-asr PRIVATE /utf-8)
    target_compile_options(parakeet-converter PRIVATE /utf-8)
    target_compile_options(parakeet-convert PRIVATE /utf-8)
endif()

install(TARGETS parakeet-asr parakeet-converter
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/parakeet
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
configure_package_config_file(
    cmake/ParakeetASRConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/ParakeetASRConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ParakeetASR
)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/ParakeetASRConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/ParakeetASRConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/ParakeetASRConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ParakeetASR
)
install(FILES README.md CHANGELOG.md LICENSE THIRD_PARTY_NOTICES.md
    DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/ParakeetASR
)
install(FILES "${ggml_SOURCE_DIR}/LICENSE"
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/ParakeetASR/GGML
)
install(FILES "${logger_SOURCE_DIR}/LICENSE"
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/ParakeetASR/core-logger
)

include(CTest)
if(BUILD_TESTING)
    add_executable(parakeet-public-api-smoke tests/public_api_smoke.cpp)
    target_link_libraries(parakeet-public-api-smoke PRIVATE Parakeet::ASR)
    if(WIN32)
        add_custom_command(TARGET parakeet-public-api-smoke POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:ggml>"
                "$<TARGET_FILE:ggml-base>"
                "$<TARGET_FILE:ggml-cpu>"
                "$<TARGET_FILE_DIR:parakeet-public-api-smoke>"
        )
    endif()
    add_test(NAME parakeet-public-api-smoke COMMAND parakeet-public-api-smoke)

    add_executable(parakeet-source-inspector-test tests/source_inspector.cpp)
    target_link_libraries(parakeet-source-inspector-test PRIVATE Parakeet::Converter)
    add_test(NAME parakeet-source-inspector COMMAND parakeet-source-inspector-test)

    add_executable(parakeet-converter-safety-test tests/converter_safety.cpp)
    target_link_libraries(parakeet-converter-safety-test PRIVATE Parakeet::Converter)
    add_test(NAME parakeet-converter-safety COMMAND parakeet-converter-safety-test)
endif()
