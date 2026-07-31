#!/bin/bash
set -e

source "/opt/ros/jazzy/setup.bash"
source "/workspaces/ros2_ws/install/setup.bash"

exec "$@"