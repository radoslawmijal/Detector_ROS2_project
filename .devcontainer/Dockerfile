FROM ros:jazzy
# Ustaw domyślną nazwę użytkownika, jeśli nie zostanie podana
ARG USERNAME=ros
ARG USER_UID=1000
ARG USER_GID=$USER_UID

# Delete user if it exists in container (e.g Ubuntu Noble: ubuntu)
RUN if id -u $USER_UID ; then userdel `id -un $USER_UID` ; fi

# Stwórz użytkownika
RUN groupadd --gid $USER_GID $USERNAME \
    && useradd --uid $USER_UID --gid $USER_GID -m $USERNAME \
    #
    # Dodaj wsparcie dla sudo
    && apt-get update \
    && apt-get install -y sudo \
    && echo $USERNAME ALL=\(root\) NOPASSWD:ALL > /etc/sudoers.d/$USERNAME \
    && chmod 0440 /etc/sudoers.d/$USERNAME

# Instalacja podstawowych zależności i zależności projektu
RUN apt-get update && apt-get install -y \
    python3-pip \
    git \
    # Narzędzia deweloperskie ROS
    ros-dev-tools \
    # Zależność systemowa dla gpiod
    libgpiod-dev \
    && rm -rf /var/lib/apt/lists/*

# Inicjalizacja rosdep
RUN if [ ! -f /etc/ros/rosdep/sources.list.d/20-default.list ]; then rosdep init; fi && rosdep update

ENV SHELL /bin/bash

# Automatyczne źródłowanie ROS 2 przy każdym otwarciu terminala
RUN echo "source /opt/ros/jazzy/setup.bash" >> /home/$USERNAME/.bashrc

# Przełącz na użytkownika nie-root
USER $USERNAME

# Ustaw katalog roboczy
WORKDIR /home/$USERNAME

CMD ["/bin/bash"]