cmake_minimum_required(VERSION 3.10)
project(detector_node LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra -Wpedantic)

# Ścieżka do biblioteki 'serial'
find_path(SERIAL_INCLUDE_DIR NAMES serial/serial.h)
find_library(SERIAL_LIBRARY NAMES serial)

# Wymagane pakiety
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(detector_interface REQUIRED)
find_package(PkgConfig REQUIRED)

pkg_check_modules(GPIOD REQUIRED libgpiodcxx)

# Pliki wykonywalne
add_executable(detector_node
    src/main.cpp
    src/detector_driver.cpp
    src/detector_node.cpp
)
add_executable(realtime_checker
    src/realtime_checker.cpp 
    src/detector_driver.cpp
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

# Ścieżka do plików nagłówkowych
target_include_directories(detector_node PRIVATE
    "include"
    ${GPIOD_INCLUDE_DIRS}
    ${SERIAL_INCLUDE_DIR}
)
target_include_directories(realtime_checker PRIVATE
    "include"
    ${GPIOD_INCLUDE_DIRS}
    ${SERIAL_INCLUDE_DIR}
)


# Łączenie biblioteki 'serial' oraz 'libgpiodcxx' z projektem
target_link_libraries(detector_node
  ${SERIAL_LIBRARY}
  ${GPIOD_LIBRARIES}
)

target_link_libraries(realtime_checker
  ${SERIAL_LIBRARY}
  ${GPIOD_LIBRARIES}
)

# Konfiguracja instalacji
install(TARGETS
    detector_node
    realtime_checker
    DESTINATION lib/${PROJECT_NAME}
)

install(FILES
    config/detector_params.yaml
    DESTINATION share/${PROJECT_NAME}/config
)

install(FILES
    launch/detector.launch.py
    DESTINATION share/${PROJECT_NAME}/launch
)

ament_package()