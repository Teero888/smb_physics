cmake_minimum_required(VERSION 3.18)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

project(smb_physics LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(SMB_PHYSICS_BACKEND "reference" CACHE STRING "Implementation: reference or optimized")
set_property(CACHE SMB_PHYSICS_BACKEND PROPERTY STRINGS reference optimized)
option(SMB_PHYSICS_TOOLS "Build development tools" OFF)
if(NOT SMB_PHYSICS_BACKEND MATCHES "^(reference|optimized)$")
  message(FATAL_ERROR "SMB_PHYSICS_BACKEND must be 'reference' or 'optimized', got '${SMB_PHYSICS_BACKEND}'")
endif()

# The two backends never share a file. Exactly one is compiled in.
file(GLOB SMB_PHYSICS_SOURCES CONFIGURE_DEPENDS src/common/*.c src/${SMB_PHYSICS_BACKEND}/*.c)
add_library(smb_physics STATIC ${SMB_PHYSICS_SOURCES})
target_include_directories(smb_physics PUBLIC include)
target_compile_options(smb_physics PRIVATE $<$<C_COMPILER_ID:GNU,Clang>:-Wall -Wextra>)

if(SMB_PHYSICS_TOOLS)
  target_compile_definitions(smb_physics PRIVATE SMB_STATS)
  foreach(tool align check_trace)
    add_executable(smb_${tool} tools/${tool}.c)
    target_link_libraries(smb_${tool} PRIVATE smb_physics)
  endforeach()
endif()
