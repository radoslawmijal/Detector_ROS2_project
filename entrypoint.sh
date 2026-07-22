#!/bin/bash
set -e

# Źródłuj instalację ROS 2 oraz zbudowanej przestrzeni roboczej
source /opt/ros/jazzy/setup.bash
source /ros2_ws/install/setup.bash

# Wykonaj polecenie przekazane do kontenera (np. z 'docker run' lub 'docker-compose')
exec "$@"