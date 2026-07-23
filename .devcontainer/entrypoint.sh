#!/bin/bash
set -e

# Załaduj środowisko ROS i Twojego workspace
source /opt/ros/jazzy/setup.bash
source /workspaces/ros2_ws/install/setup.bash

# Wykonaj komendę przekazaną do kontenera (np. z docker-compose)
exec "$@"