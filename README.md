<div align="right">
  <b>🇬🇧 English</b> | <a href="README.pl.md">🇵🇱 Polski</a>
</div>

# PWM Detector System (ROS2)

This project is a system based on ROS2 (Jazzy distribution), designed for the operation, configuration, and monitoring of a hardware PWM detector. It consists of a communication node (`detector_node`), a graphical operator interface (`operator_node`), and auxiliary tools.

## Table of Contents
1. Functionality
2. Communication Frame Structure
3. Running (Local)
4. Running (Docker)
5. Documentation
6. Application Screenshots

---

## Functionality

The system consists of several key components:

### Operator Node (`operator_node`)
A graphical user interface (GUI) based on Qt6, which allows for full interaction with the system.

*   **Operator Panel:**
    *   Real-time visualization of the state of the 12 detector channels.
    *   Sending `START` and `STOP` commands to the device.
    *   Selection of the target panel (Panel 1, 2, 3, or All).
*   **Parameters:**
    *   Reading and writing two groups of configuration parameters.
    *   Setting default parameter values.
    *   Adjusting detector sensitivity in 6 predefined steps (0-100%).
    *   Saving and loading parameter configurations to/from a `*.json` file.
    *   Selection of the target panel.
    *   **Developer Tool:** Visualization of raw frames (sent and received) for protocol debugging.
*   **Chart:**
    *   A dynamic chart presenting data from all 12 channels in real-time.
    *   Ability to toggle the visibility of individual channels and entire panels.
    *   Function to save chart data to a `*.csv` file.
    *   Button to clear data on the chart.
    *   Button to send a detector output zeroing command.
    *   Selection of the target panel.
*   **Notes:**
    *   A simple text editor for saving notes and comments about tests.
    *   Ability to save notes to a `*.txt` file.
Additionally, logs are provided with the status of the operator and detector. They are displayed at the bottom of the panel and in the terminal.


### Detector Node (`detector_node`)
A backend node that manages direct communication with the hardware.

*   Provides a ROS2 service `/detector_command` to receive commands from the GUI.
*   Publishes measurement data from the detector on the `/detector_data` topic.
*   Includes a driver (`DetectorDriver`) for low-level communication via a serial port (RS-485), with support for a direction pin on platforms like Raspberry Pi.
*   Logs are provided in the terminal with the detector's operational status.


### Simulator (`mock_detector.py`)
A Python script that simulates the operation of the physical device on a virtual serial port. It allows for software development and testing without access to the hardware.

---

## Communication Frame Structure

Communication with the device is carried out using frames with a defined structure. The byte layout in a frame is shown below.

| Byte 0 | Byte 1  | Byte 2  | Bytes 3-10 | Bytes 11-12 |
|:------:|:-------:|:-------:|:----------:|:-----------:|
| `0x3A` | Address | Command | Data       | CRC16       |

*   **Start (1 byte):** Always `0x3A`.
*   **Address (1 byte):** Target panel address (`48` for P1, `49` for P2, `50` for P3, `255` for all).
*   **Command (1 byte):** Hexadecimal operation code (e.g., `0x53` for START).
*   **Data (0-8 bytes):** Optional data required by the command.
*   **CRC (2 bytes):** 16-bit checksum (little-endian).

---

## Running (Local)

### Requirements
*   Linux operating system (e.g., Ubuntu 24.04)
*   ROS2 Jazzy
*   `colcon` build tools
*   Qt6 development libraries (`qt6-base-dev`, `qt6-charts-dev`)
*   `socat` for creating virtual serial ports (for the simulator)

### Steps

1.  **Clone the repository:**
    ```bash
    git clone https://github.com/radoslawmijal/Detector_ROS2_project ros2_ws/src
    cd ros2_ws
    ```

2.  **Install ROS2 dependencies:**
    ```bash
    rosdep install --from-paths src --ignore-src -y --rosdistro jazzy
    ```

3.  **Build the workspace:**
    ```bash
    colcon build
    ```

4.  **Source the environment:**
    In each terminal, source the ROS setup file:
    ```bash
    source /opt/ros/jazzy/setup.bash
    ```

5.  **Run the detector node:**
    In the first terminal, source the setup files and run `detector_node`:
    ```bash
    source install/setup.bash
    ros2 launch detector_node detector.launch.py
    #OR 
    ros2 run detector_node detector_node
    ```

6.  **Run the operator node (GUI):**
    In a second terminal, source the setup files and run `operator_node`:
    ```bash
    source install/setup.bash
    ros2 run operator_node operator_node
    ```

The difference between `ros2 run` and `ros2 launch` is the ability to specify parameters, such as baudrate, port, and program versions for RPi or a laptop. To do this, you need to modify the `detector_params.yaml` file and select the appropriate parameters.

---

## Running (Docker)

Using Docker is the recommended method for running the project, as it provides a consistent and isolated environment.

### Requirements
*   Docker
*   Docker Compose
*   For the development environment: Visual Studio Code with the "Dev Containers" extension.

### Option 1: Development Environment (VS Code)

This method is ideal for active code development and debugging.

1.  Clone the repository.
2.  Open the project folder (`ros2_ws`) in Visual Studio Code.
3.  VS Code will automatically detect the `.devcontainer/devcontainer.json` file. Click the **"Reopen in Container"** notification.
4.  Wait for VS Code to build the Docker image and start the development container.
5.  Once the container is running, open a terminal in VS Code (`Terminal -> New Terminal`). All subsequent commands are executed **inside the container**.
6.  Build the workspace:
    ```bash
    colcon build
    ```
7.  Run the application (in separate terminals):
    ```bash
    # Terminal 1
    source install/setup.bash
    ros2 launch detector_node detector.launch.py

    # Terminal 2
    source install/setup.bash
    ros2 run operator_node operator_node
    ```

**Note:** If you change the Docker configuration files (e.g., `Dockerfile`, `docker-compose.yml`), you may need to rebuild the container. Use the `Dev Containers: Rebuild Container` command from the VS Code command palette (Ctrl+Shift+P). Changes to the C++ or Python source code only require re-running `colcon build` inside the container.

### Option 2: Running the application (directly with Docker Compose)

This method is used to build the production image (`docker/Dockerfile`, `runner` stage) and run **one of the two nodes**—`detector_node` or `operator_node`—from the `docker/docker-compose.run.yml` file. Both nodes use the same image (`witi_project/ros2_run:jazzy`), so the image is effectively built once, and the node selection is done using a Compose **profile**.

1.  **(For `operator_node` only) Grant GUI display permissions:**
    To allow the container with the graphical interface to display a window on your desktop, run the following on the host:
    ```bash
    xhost +local:docker
    ```

2.  **Build the image (optional—`up` will do this automatically on the first run):**
    ```bash
    docker compose -f docker/docker-compose.run.yml build
    ```

3.  **Run the selected node by specifying a profile:**

    Detector node (communicates with hardware via the serial port):
    ```bash
    docker compose -f docker/docker-compose.run.yml --profile detector up
    ```

    Operator node (Qt GUI):
    ```bash
    docker compose -f docker/docker-compose.run.yml --profile operator up
    ```

    To stop the service, press `Ctrl+C` in the same terminal or run (with the same profile) `docker compose -f docker/docker-compose.run.yml --profile <detector|operator> down` from another terminal.

    **Serial Port:** By default, `detector_node` maps `/dev/ttyUSB0` from the host. If your device is visible at a different path (e.g., a USB-to-RS485 converter on another port), override the `SERIAL_PORT` variable:
    ```bash
    SERIAL_PORT=/dev/ttyACM0 docker compose -f docker/docker-compose.run.yml --profile detector up
    ```
---

## Documentation

To generate the documentation locally, make sure you have Doxygen installed, and then run the following command in the main project directory (`ros2_ws`):
```bash
doxygen Doxyfile
```
The generated documentation will be located in the `doc/html/` directory.

---

## Application Screenshots

### "Operator Panel" Tab
![Operator Panel](images/Panel_Operatorski.png)

### "Parameters" Tab
![Parameters](images/Parametry.png)

### "Chart" Tab
![Chart](images/Wykres.png)

### "Notes" Tab
![Notes](images/Notatki.png)
