cmake_minimum_required(VERSION 3.13)

message(STATUS "igor_vimes")

project(igor_vimes
    DESCRIPTION "Vimes asset inspection library for Igor"
    LANGUAGES CXX)

set(VIMES_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vimes/")
set(VIMES_HEADERS_DIR "${CMAKE_CURRENT_SOURCE_DIR}")

file(GLOB_RECURSE VIMES_SOURCES LIST_DIRECTORIES false "${VIMES_SRC_DIR}*.c*")
file(GLOB_RECURSE VIMES_HEADERS LIST_DIRECTORIES false "${VIMES_SRC_DIR}*.h*" "${VIMES_SRC_DIR}*.inl")
list(APPEND VIMES_SOURCES ${VIMES_HEADERS})

add_library(igor_vimes SHARED ${VIMES_SOURCES})

target_include_directories(igor_vimes
    PRIVATE
    ${JSON_HEADERS_DIR}
    PUBLIC
    ${VIMES_HEADERS_DIR})

target_compile_features(igor_vimes PRIVATE cxx_std_20)

if(IS_GNU)
    target_compile_definitions(igor_vimes PRIVATE -D__VIMES_BUILDING_DLL__ -D_cplusplus=201703L ${IGOR_GNU_BUILD_TYPE})
    target_compile_options(igor_vimes PRIVATE -std=c++20)
    target_link_libraries(igor_vimes PUBLIC igor iaux)
endif()

set_property(TARGET igor_vimes PROPERTY FOLDER ${TOOLS_FOLDER})
source_group_special("${VIMES_SOURCES}" ${VIMES_SRC_DIR})
