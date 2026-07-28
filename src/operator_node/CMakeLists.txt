cmake_minimum_required(VERSION 3.8)

project(operator_node)

# Standard C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Paczki ROS2
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(detector_interface REQUIRED)

# --- Qt ---
# Automatyczna obsługa plików .ui, .qrc i makra Q_OBJECT
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Znajdź paczkę Qt6 - wystarczy znaleźć najwyższy wymagany komponent
find_package(Qt6 REQUIRED COMPONENTS Widgets Charts)
# --- End Qt Configuration ---

# Węzeł operatora
add_executable(operator_node
    src/main.cpp
    src/operator_node.cpp
    src/window.cpp
    include/operator_node/window.hpp
    include/operator_node/operator_node.hpp
)

# Dołączanie lokalnych plików nagłówkowych
target_include_directories(operator_node PRIVATE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Użycie makra ament do obsługi wszystkich zależności (ROS i systemowych).
# To jest preferowany, czystszy sposób w ROS2.
ament_target_dependencies(operator_node
    rclcpp
    detector_interface
)

# Linkowanie bibliotek Qt6
target_link_libraries(operator_node
    Qt6::Widgets Qt6::Charts
)

# Instalacja pliku wykonywalnego
install(TARGETS operator_node DESTINATION lib/${PROJECT_NAME})

# Finalna komenda ament
ament_package()
