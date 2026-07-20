# Obraz bazowy
# Wybieramy oficjalny obraz ROS 2 Jazzy dla architektury ARM64 (dla Raspberry Pi).
# `ros-base` zawiera narzędzia do budowania, ale nie zawiera narzędzi GUI.
FROM ros:jazzy-ros-base

#  Ustawienie środowiska
# Unikamy interaktywnych promptów podczas instalacji pakietów.
ENV DEBIAN_FRONTEND=noninteractive

# Instalacja zależności systemowych
# - `ros-dev-tools`: zawiera kluczowe narzędzia jak colcon i rosdep.
# - `ros-jazzy-serial-driver`: biblioteka do obsługi portu szeregowego, której używa Twój driver.
# - `git`: przydatne do zarządzania kodem.
RUN apt-get update && apt-get install -y \
    ros-dev-tools \
    ros-jazzy-serial-driver \
    git \
    && rm -rf /var/lib/apt/lists/*

# Stworzenie i ustawienie katalogu roboczego dla workspace
WORKDIR /ros2_ws

# Kopiowanie kodu źródłowego
# Kopiujemy tylko katalog `src` z Twojego projektu. Reszta zostanie wygenerowana wewnątrz kontenera.
COPY src ./src

# Instalacja zależności ROS 2
# `rosdep` automatycznie przeczyta pliki `package.xml` i zainstaluje wymagane pakiety ROS.
RUN rosdep init && \
    rosdep update && \
    rosdep install --from-paths src --ignore-src -r -y

# Budowanie workspace
# Używamy `colcon build`, aby skompilować Twoje pakiety.
RUN . /opt/ros/jazzy/setup.sh && \
    colcon build --symlink-install

# Ustawienie polecenia startowego
# To polecenie zostanie wykonane, gdy kontener zostanie uruchomiony.
CMD ["/bin/bash", "-c", "source /ros2_ws/install/setup.bash && ros2 run detector_node detector_node"]