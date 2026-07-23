cmake_minimum_required(VERSION 3.8)
project(detector_node)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic)

# Wymagane pakiety
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(detector_interface REQUIRED)

# Użycie PkgConfig do znalezienia libgpiodcxx
find_package(PkgConfig REQUIRED)
pkg_check_modules(GPIOD REQUIRED libgpiodcxx)

# --- Zarządzanie biblioteką 'serial' za pomocą FetchContent ---
include(FetchContent)
FetchContent_Declare(
  serial_project # Zmieniamy nazwę, aby uniknąć konfliktu z naszą własną biblioteką
  GIT_REPOSITORY https://github.com/wjwwood/serial.git
  GIT_TAG 1.2.1
)

# Ta metoda jedynie pobiera kod źródłowy, ale nie próbuje go budować za pomocą jego własnego CMakeLists.txt
FetchContent_GetProperties(serial_project)
if(NOT serial_project_POPULATED)
  FetchContent_Populate(serial_project)
endif()

# Tworzymy własną, bibliotekę ze źródeł pobranych przez FetchContent.
add_library(serial STATIC
    ${serial_project_SOURCE_DIR}/src/serial.cc
    ${serial_project_SOURCE_DIR}/src/impl/unix.cc
)
target_include_directories(serial PUBLIC ${serial_project_SOURCE_DIR}/include)
# --- Koniec zarządzania biblioteką 'serial' ---

# Główny węzeł detektora
add_executable(detector_node
    src/main.cpp
    src/detector_node.cpp
    src/detector_driver.cpp
)

# Węzeł diagnostyczny
add_executable(realtime_checker
    src/realtime_checker.cpp 
)

# Zależności ament
ament_target_dependencies(detector_node
  rclcpp
  detector_interface
)
ament_target_dependencies(realtime_checker
  rclcpp
  detector_interface
)

# Dołączenie lokalnych plików nagłówkowych
target_include_directories(detector_node PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
    ${GPIOD_INCLUDE_DIRS}
)

# Linkowanie bibliotek
target_link_libraries(detector_node
  serial
  ${GPIOD_LIBRARIES}
)

# Konfiguracja instalacji
install(TARGETS
    detector_node
    realtime_checker
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY 
    config 
    launch 
    DESTINATION 
  share/${PROJECT_NAME})

ament_package()