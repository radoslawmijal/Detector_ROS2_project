#!/bin/bash
set -e

# Ten skrypt jest punktem wejściowym dla kontenera produkcyjnego.
# Jego zadaniem jest załadowanie środowiska ROS2 oraz zbudowanego workspace,
# a następnie wykonanie komendy przekazanej do kontenera.

source "/opt/ros/jazzy/setup.bash"
source "/workspaces/ros2_ws/install/setup.bash"

exec "$@"