Docker:
# Aby uruchomić główny węzeł detektora:
docker-compose -f docker-compose.run.yml up detector_node

# Aby uruchomić węzeł diagnostyczny (w innym terminalu):
docker-compose -f docker-compose.run.yml up realtime_checker


Uruchomienie:
source opt/ros/jazzy/install/setup.bash
source install/setup.bash

ros2 run detector_node detector_node 
(Domyślny port to fizyczny na detektorze)
ros2 run detector_node detector_node --ros-args --params-file src/detector_node/config/mock_detector_params.yaml
lub
ros2 run detector_node detector_node --ros-args -p serial_port:=/tmp/ttyV0

Wysłanie komendy:
Odczyt parametrow panelu nr 1
ros2 service call /detector_command detector_interface/srv/SendCommand "{adrr: 1, command: 85, data_bytes: []}"

Ustawienie parametrów
ros2 service call /detector_command detector_interface/srv/SendCommand "{adrr: 1, command: 80, data_bytes: [11, 22, 33, 44, 55, 66, 77, 88]}"

Start:
ros2 service call /detector_command detector_interface/srv/SendCommand "{adrr: 255, command: 83, data_bytes: []}"

Stop:
ros2 service call /detector_command detector_interface/srv/SendCommand "{adrr: 255, command: 72, data_bytes: []}"

Subscriber command:
ros2 topic echo /detector_data --qos-reliability best_effort

Plik launch:
ros2 launch detector_node detector.launch.py
przy uruchamianiu, upewnić się, że został zrobiony colcon build, aby plik .yaml trafil
do katalogu install, a nastepnie zrobiono source install/setup.bash

Skrypt: 
python3 mock_detector.py

Wirtualne porty:
socat -d -d pty,raw,echo=0,link=/tmp/ttyV0 pty,raw,echo=0,link=/tmp/ttyV1


pin 18 - dricetion
konwerter, max3485
