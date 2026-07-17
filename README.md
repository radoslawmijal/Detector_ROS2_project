Uruchomienie:
source opt/ros/jazzy/install/setup.bash
source install/setup.bash

ros2 run detector_node detector_node 
(Domyślny port to fizyczny na detektorze)
ros2 run detector_node detector_node --ros-args --params-file src/detector_node/config/mock_detector_params.yaml

Skrypt: 
python3 mock_detector.py

Wirtualne porty:
socat -d -d pty,raw,echo=0,link=/tmp/ttyV0 pty,raw,echo=0,link=/tmp/ttyV1
