# ==================================================================
# Stage 1: dev - The development environment
# Używany przez VS Code Dev Containers do pracy nad kodem.
# ==================================================================
FROM ros:jazzy AS dev

# --- Konfiguracja użytkownika i uprawnień ---
ARG USERNAME=ros
ARG USER_UID=1000
ARG USER_GID=$USER_UID
RUN if id -u $USER_UID ; then userdel `id -un $USER_UID` ; fi
RUN groupadd --gid $USER_GID $USERNAME \
    && useradd --uid $USER_UID --gid $USER_GID -m $USERNAME \
    && apt-get update \
    && apt-get install -y sudo \
    && echo $USERNAME ALL=\(root\) NOPASSWD:ALL > /etc/sudoers.d/$USERNAME \
    && chmod 0440 /etc/sudoers.d/$USERNAME

# --- Instalacja zależności systemowych i narzędzi ROS ---
RUN apt-get update && apt-get install -y \
    python3-pip \
    git \
    ros-dev-tools \
    libgpiod-dev \
    qt6-base-dev \
    qt6-charts-dev \
    && rm -rf /var/lib/apt/lists/*

# --- Inicjalizacja rosdep ---
RUN if [ ! -f /etc/ros/rosdep/sources.list.d/20-default.list ]; then rosdep init; fi && \
    rosdep update

# --- Konfiguracja środowiska użytkownika ---
USER $USERNAME
WORKDIR /home/$USERNAME
RUN echo "source /opt/ros/jazzy/setup.bash" >> /home/$USERNAME/.bashrc
ENV SHELL /bin/bash

# ==================================================================
# Stage 2: builder - Kompiluje projekt na potrzeby produkcji
# Dziedziczy z 'dev', aby mieć dostęp do wszystkich narzędzi.
# ==================================================================
FROM dev AS builder

USER root
WORKDIR /workspaces/ros2_ws

# Skopiuj cały kod źródłowy (respektując .dockerignore)
COPY . .

# Zainstaluj zależności ROS i zbuduj workspace
RUN rosdep update && rosdep install --from-paths src --ignore-src -y --rosdistro jazzy
RUN . /opt/ros/jazzy/setup.sh && colcon build

# ==================================================================
# Stage 3: runner - Finalny, lekki obraz produkcyjny
# ==================================================================
FROM ros:jazzy-ros-base AS runner

# Instaluje tylko zależności uruchomieniowe
# Uwaga: na Ubuntu Noble (bazie ros:jazzy) biblioteka współdzielona libgpiodcxx
# jest częścią pakietu libgpiod2t64 (przejście na 64-bitowy time_t),
# a nie osobnego pakietu "libgpiodcxx1", stąd poniższa nazwa.
RUN apt-get update && apt-get install -y --no-install-recommends \
    libgpiod2t64 \
    libqt6core6 \
    libqt6gui6 \
    libqt6widgets6 \
    libqt6charts6 \
    && rm -rf /var/lib/apt/lists/*

# Kopiuje tylko skompilowaną aplikację z etapu 'builder'
WORKDIR /workspaces/ros2_ws
COPY --from=builder /workspaces/ros2_ws/install ./install

# Kopiuje i ustawia skrypt wejściowy
COPY docker/entrypoint.sh /entrypoint.sh
RUN chmod +x /entrypoint.sh
ENTRYPOINT ["/entrypoint.sh"]
CMD ["bash"]