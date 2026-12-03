cmake_minimum_required(VERSION 3.28)
project(JungleArcade LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_SHARED_LIBS "Build shared libraries" OFF)

find_package(SFML 3 COMPONENTS Graphics Window System Audio QUIET)

if(NOT SFML_FOUND)
  include(FetchContent)

  # Compatibilidad con CMake 4.x para subdependencias de SFML 3.0.0
  if(NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
  endif()

  set(SFML_BUILD_AUDIO ON CACHE BOOL "" FORCE)
  set(SFML_BUILD_GRAPHICS ON CACHE BOOL "" FORCE)
  set(SFML_BUILD_WINDOW ON CACHE BOOL "" FORCE)
  set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
  set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(SFML_BUILD_TEST_SUITE OFF CACHE BOOL "" FORCE)
  set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)

  FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.0
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM
  )
  FetchContent_MakeAvailable(SFML)
endif()

add_executable(JungleArcade
  main.cpp
  src/Animation.cpp
  src/BaseScene.cpp
  src/Character.cpp
  src/EndScene.cpp
  src/Enemy.cpp
  src/Game.cpp
  src/Global.cpp
  src/MenuScene.cpp
  src/PlayScene.cpp
  src/ResourceManager.cpp
  # Archivos inactivos excluidos hasta su integracion:
  # src/Collider.cpp
  # src/Terrain.cpp
)

target_include_directories(JungleArcade PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/headers/include"
)

target_link_libraries(JungleArcade PRIVATE
  SFML::Graphics
  SFML::Window
  SFML::System
  SFML::Audio
)

if(MSVC)
  target_compile_options(JungleArcade PRIVATE /W4)
else()
  target_compile_options(JungleArcade PRIVATE -Wall -Wextra)
endif()

set_target_properties(JungleArcade PROPERTIES
  VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:JungleArcade>"
)

add_custom_command(
  TARGET JungleArcade POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    "$<TARGET_FILE_DIR:JungleArcade>/assets"
  COMMENT "Copiando assets al directorio del ejecutable..."
)
