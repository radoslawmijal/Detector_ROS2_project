<div align="right">
  <a href="README.md">🇬🇧 English</a> | <b>🇵🇱 Polski</b>
</div>

# System Detektora PWM (ROS2)

Projekt ten jest systemem opartym na ROS2 (dystrybucja Jazzy), przeznaczonym do obsługi, konfiguracji i monitorowania sprzętowego detektora PWM. Składa się z węzła komunikacyjnego (`detector_node`), interfejsu graficznego operatora (`operator_node`) oraz narzędzi pomocniczych.

## Spis treści
1. Funkcjonalność
2. Struktura Ramki Komunikacyjnej
3. Uruchomienie (Lokalne)
4. Uruchomienie (Docker)
5. Dokumentacja
6. Zrzuty Ekranu Aplikacji

---

## Funkcjonalność

System składa się z kilku kluczowych komponentów:

### Węzeł Operatora (`operator_node`)
Interfejs graficzny (GUI) oparty na Qt6, który umożliwia pełną interakcję z systemem.

*   **Panel Operatora:**
    *   Wizualizacja stanu 12 kanałów detektora w czasie rzeczywistym.
    *   Wysyłanie komend `START` i `STOP` do urządzenia.
    *   Wybór panelu docelowego (Panel 1, 2, 3 lub Wszystkie).
*   **Parametry:**
    *   Odczyt i zapis dwóch grup parametrów konfiguracyjnych.
    *   Ustawianie domyślnych wartości parametrów.
    *   Regulacja czułości detektora w 6 predefiniowanych krokach (0-100%).
    *   Zapis i odczyt konfiguracji parametrów do/z pliku `*.json`.
    *   Wybór panelu docelowego.
    *   **Narzędzie deweloperskie:** Wizualizacja surowych ramek (wysłanej i odebranej) w celu debugowania protokołu.
*   **Wykres:**
    *   Dynamiczny wykres prezentujący dane ze wszystkich 12 kanałów w czasie rzeczywistym.
    *   Możliwość włączania i wyłączania widoczności poszczególnych kanałów oraz całych paneli.
    *   Funkcja zapisu danych z wykresu do pliku `*.csv`.
    *   Przycisk do czyszczenia danych na wykresie.
    *   Przycisk do wysłania komendy zerowania wykrywacza.
    *   Wybór panelu docelowego. 
*   **Notatki:**
    *   Prosty edytor tekstu do zapisywania uwag i komentarzy dotyczących testów.
    *   Możliwość zapisu notatek do pliku `*.txt`.
Ponadto zapewnione są logi, ze statusem działania operatora i detektora. Wyświetlane są one w dolnej części panelu oraz w terminalu.


### Węzeł Detektora (`detector_node`)
Węzeł backendowy, który zarządza bezpośrednią komunikacją ze sprzętem.

*   Udostępnia serwis ROS2 `/detector_command` do przyjmowania komend z GUI.
*   Publikuje dane pomiarowe z detektora na topiku `/detector_data`.
*   Zawiera sterownik (`DetectorDriver`) do niskopoziomowej komunikacji przez port szeregowy (RS-485), z obsługą pinu kierunku na platformach takich jak Raspberry Pi.
* Zapewnione są logi w terminalu, ze statusem działania detektora.


### Symulator (`mock_detector.py`)
Skrypt w języku Python, który symuluje działanie fizycznego urządzenia na wirtualnym porcie szeregowym. Umożliwia rozwój i testowanie oprogramowania bez dostępu do sprzętu.

---

## Struktura Ramki Komunikacyjnej

Komunikacja z urządzeniem odbywa się za pomocą ramek o zdefiniowanej strukturze. Poniżej przedstawiono układ bajtów w ramce.

| Bajt 0 | Bajt 1 | Bajt 2 | Bajty 3-10 | Bajty 11-12 |
|:------:|:------:|:------:|:----------:|:-----------:|
| `0x3A` | Adres  | Komenda| Dane       | CRC16       |

*   **Start (1 bajt):** Zawsze `0x3A`.
*   **Adres (1 bajt):** Adres panelu docelowego (`48` dla P1, `49` dla P2, `50` dla P3, `255` dla wszystkich).
*   **Komenda (1 bajt):** Kod heksadecymalny operacji (np. `0x53` dla START).
*   **Dane (0-8 bajtów):** Opcjonalne dane wymagane przez komendę.
*   **CRC (2 bajty):** 16-bitowa suma kontrolna (little-endian).

---

## Uruchomienie (Lokalne)

### Wymagania
*   System operacyjny Linux (np. Ubuntu 24.04)
*   ROS2 Jazzy
*   Zestaw narzędzi `colcon`
*   Biblioteki deweloperskie Qt6 (`qt6-base-dev`, `qt6-charts-dev`)
*   `socat` do tworzenia wirtualnych portów szeregowych (dla symulatora)

### Kroki

1.  **Sklonuj repozytorium:**
    ```bash
    git clone https://github.com/radoslawmijal/Detector_ROS2_project ros2_ws/src
    cd ros2_ws
    ```

2.  **Zainstaluj zależności ROS2:**
    ```bash
    rosdep install --from-paths src --ignore-src -y --rosdistro jazzy
    ```

3.  **Zbuduj workspace:**
    ```bash
    colcon build
    ```

4.  **Przygotuj środowisko:**
    W każdym terminalu, załaduj zmienne ros:
    ```bash
    source opt/ros/jazzy/setup.bash
    ```

5.  **Uruchom węzeł detektora:**
    W pierwszym terminalu, załaduj zmienne i uruchom `detector_node`:
    ```bash
    source install/setup.bash
    ros2 launch detector_node detector_node.launch.py
    #LUB 
    ros2 run detector_node detector_node
    ```

6.  **Uruchom węzeł operatora (GUI):**
    W drugim terminalu, załaduj zmienne i uruchom `operator_node`:
    ```bash
    source install/setup.bash
    ros2 run operator_node operator_node
    ```

Różnica między `ros2 run` a `ros2 launch`, to możliwość wyboru parametrów, takich jak baudrate, port oraz wersje programu dla RPi lub na laptopa. 
Aby to zrobić, należy zmodyfikować plik `detector.params.yaml` i wybrać odpowiednie parametry.

---

## Uruchomienie (Docker)

Użycie Dockera jest zalecaną metodą uruchomienia projektu, ponieważ zapewnia spójne i izolowane środowisko.

### Wymagania
*   Docker
*   Docker Compose
*   Dla środowiska deweloperskiego: Visual Studio Code z rozszerzeniem "Dev Containers".

### Opcja 1: Środowisko deweloperskie (VS Code)

Ta metoda jest idealna do aktywnego rozwoju i debugowania kodu.

1.  Sklonuj repozytorium.
2.  Otwórz folder projektu (`ros2_ws`) w Visual Studio Code.
3.  VS Code automatycznie wykryje plik `.devcontainer/devcontainer.json`. Kliknij powiadomienie **"Reopen in Container"**.
4.  Poczekaj, aż VS Code zbuduje obraz Docker i uruchomi kontener deweloperski.
5.  Po uruchomieniu kontenera, otwórz terminal w VS Code (`Terminal -> New Terminal`). Wszystkie poniższe komendy wykonujesz **wewnątrz kontenera**.
6.  Zbuduj workspace:
    ```bash
    colcon build
    ```
7.  Uruchom aplikację (w osobnych terminalach):
    ```bash
    # Terminal 1
    source install/setup.bash
    ros2 launch detector_node detector.launch.py

    # Terminal 2
    source install/setup.bash
    ros2 run operator_node operator_node
    ```

**Uwaga:** Jeśli zmienisz pliki konfiguracyjne Dockera (np. `Dockerfile`, `docker-compose.yml`), może być konieczne przebudowanie kontenera. Użyj komendy `Dev Containers: Rebuild Container` z palety komend VS Code (Ctrl+Shift+P). Zmiany w kodzie źródłowym C++ lub Python wymagają jedynie ponownego uruchomienia `colcon build` wewnątrz kontenera.

### Opcja 2: Uruchomienie aplikacji (bezpośrednio z Docker Compose)

Ta metoda służy do zbudowania obrazu produkcyjnego (`docker/Dockerfile`, etap `runner`) i uruchomienia **jednego z dwóch węzłów** — `detector_node` albo `operator_node` — z pliku `docker/docker-compose.run.yml`. Oba węzły korzystają z tego samego obrazu (`witi_project/ros2_run:jazzy`), więc obraz efektywnie budowany jest raz, a wybór węzła odbywa się za pomocą **profilu** Compose.

1.  **(Tylko dla `operator_node`) Nadaj uprawnienia do wyświetlania GUI:**
    Aby kontener z interfejsem graficznym mógł wyświetlić okno na Twoim pulpicie, wykonaj na hoście:
    ```bash
    xhost +local:docker
    ```

2.  **Zbuduj obraz (opcjonalne — `up` zrobi to automatycznie przy pierwszym uruchomieniu):**
    ```bash
    docker compose -f docker/docker-compose.run.yml build
    ```

3.  **Uruchom wybrany węzeł, wskazując profil:**

    Węzeł detektora (komunikuje się ze sprzętem po porcie szeregowym):
    ```bash
    docker compose -f docker/docker-compose.run.yml --profile detector up
    ```

    Węzeł operatora (GUI Qt):
    ```bash
    docker compose -f docker/docker-compose.run.yml --profile operator up
    ```

    Aby zatrzymać usługę, naciśnij `Ctrl+C` w tym samym terminalu lub uruchom (z tym samym profilem) `docker compose -f docker/docker-compose.run.yml --profile <detector|operator> down` z innego terminalu.

    **Port szeregowy:** domyślnie `detector_node` mapuje `/dev/ttyUSB0` z hosta. Jeśli Twoje urządzenie widoczne jest pod inną ścieżką (np. konwerter USB-RS485 na innym porcie), nadpisz zmienną `SERIAL_PORT`:
    ```bash
    SERIAL_PORT=/dev/ttyACM0 docker compose -f docker/docker-compose.run.yml --profile detector up
    ```
---

## Dokumentacja

Aby wygenerować dokumentację lokalnie, upewnij się, że masz zainstalowany Doxygen, a następnie wykonaj w głównym katalogu projektu (`ros2_ws`):
```bash
doxygen Doxyfile
```
Wygenerowana dokumentacja znajdzie się w katalogu `doc/html/`.

---

## Zrzuty Ekranu Aplikacji

### Zakładka "Panel Operatora"
![Panel Operatora](images/Panel_Operatorski.png)

### Zakładka "Parametry"
![Parametry](images/Parametry.png)

### Zakładka "Wykres"
![Wykres](images/Wykres.png)

### Zakładka "Notatki"
![Notatki](images/Notatki.png)