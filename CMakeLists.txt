cmake_minimum_required(VERSION 3.20)

project("aglea" CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE SRC CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")

add_library(${PROJECT_NAME} ${SRC})
target_include_directories(${PROJECT_NAME} PUBLIC include)
target_include_directories(${PROJECT_NAME} PRIVATE include/aglea)

set(AGLEA_FLAGS "" CACHE STRING "C++ compile flags for aglea")
target_compile_options(${PROJECT_NAME} PRIVATE "SHELL:${AGLEA_FLAGS}")
target_link_options(${PROJECT_NAME} PRIVATE "SHELL:${AGLEA_FLAGS}")

# Link glfw
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
include(FetchContent)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.5.1
    GIT_PROGRESS TRUE
)
FetchContent_MakeAvailable(glfw)
target_link_libraries(${PROJECT_NAME} PUBLIC glfw)

# Link ffmpeg
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBAV REQUIRED IMPORTED_TARGET
    libavcodec
    libavformat
    libavutil
    libswscale
)
target_link_libraries(${PROJECT_NAME} PUBLIC PkgConfig::LIBAV)

# Link Vulkan
find_package(Vulkan REQUIRED)
target_link_libraries(${PROJECT_NAME} PUBLIC Vulkan::Vulkan)

# Install header-only library
set(LIBS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs")
set(LIBS_OUTPUT "${LIBS_DIR}/tiny_obj_loader.h")
add_custom_command(
    OUTPUT ${LIBS_OUTPUT}
    COMMAND ${CMAKE_COMMAND} -E make_directory "${LIBS_DIR}"
    COMMAND curl -o "${LIBS_DIR}/tiny_obj_loader.h" -O https://raw.githubusercontent.com/tinyobjloader/tinyobjloader/release/tiny_obj_loader.h
    COMMENT "Installing libs"
)
add_custom_target(libs ALL DEPENDS ${LIBS_OUTPUT})
add_dependencies(${PROJECT_NAME} libs)
target_sources(${PROJECT_NAME} PRIVATE ${LIBS_OUTPUT})
target_include_directories(${PROJECT_NAME} PRIVATE libs)

# Link-time optimization
option(AGLEA_LTO "Enable Link-time Optimization" ON)
if(AGLEA_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT ipo_supported OUTPUT ipo_output)
    if(ipo_supported)
        set_target_properties(${PROJECT_NAME} PROPERTIES INTERPROCEDURAL_OPTIMIZATION TRUE)
    endif()
endif()

# Build test
option(AGLEA_BUILD_TEST OFF)

if (AGLEA_BUILD_TEST)
    file(GLOB_RECURSE TEST_SRC CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/include/*.hpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/src/*.cpp")

    add_executable(test ${TEST_SRC})
    target_include_directories(test PRIVATE tests/include)
    target_compile_options(test PRIVATE "SHELL:${AGLEA_FLAGS}" -Wno-c23-extensions)
    target_link_options(test PRIVATE "SHELL:${AGLEA_FLAGS}")

    # Build test's shader
    find_package(Vulkan REQUIRED COMPONENTS glslc)

    set(SHADER_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/tests/shaders)
    set(SHADER_BIN_DIR ${CMAKE_CURRENT_SOURCE_DIR}/tests/shaders/dist)

    file(GLOB_RECURSE SHADER_SOURCES CONFIGURE_DEPENDS
        ${SHADER_SRC_DIR}/*.vert
        ${SHADER_SRC_DIR}/*.frag
        ${SHADER_SRC_DIR}/*.comp
    )

    set(SPIRV_OUTPUTS)
    foreach(SHADER ${SHADER_SOURCES})
        file(RELATIVE_PATH NAME ${SHADER_SRC_DIR} ${SHADER})
        set(OUT ${SHADER_BIN_DIR}/${NAME}.spv)
        add_custom_command(
            OUTPUT ${OUT}
            COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADER_BIN_DIR}
            COMMAND Vulkan::glslc ${SHADER} -o ${OUT}
            DEPENDS ${SHADER}
            COMMENT "Compiling ${NAME}"
            VERBATIM
        )
        list(APPEND SPIRV_OUTPUTS ${OUT})
    endforeach()

    add_custom_target(test_shaders ALL DEPENDS ${SPIRV_OUTPUTS})
    add_dependencies(test test_shaders)
    target_sources(test PRIVATE ${SPIRV_OUTPUTS})

    # Link test with aglea
    target_link_libraries(test PRIVATE ${PROJECT_NAME})
endif()