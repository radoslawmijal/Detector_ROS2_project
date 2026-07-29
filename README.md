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
    *   **Narzędzie deweloperskie:** Wizualizacja surowych ramek (wysłanej i odebranej) w celu debugowania protokołu.
*   **Wykres:**
    *   Dynamiczny wykres prezentujący dane ze wszystkich 12 kanałów w czasie rzeczywistym.
    *   Możliwość włączania i wyłączania widoczności poszczególnych kanałów oraz całych paneli.
    *   Funkcja zapisu danych z wykresu do pliku `*.csv`.
    *   Przycisk do czyszczenia danych na wykresie.
*   **Notatki:**
    *   Prosty edytor tekstu do zapisywania uwag i komentarzy dotyczących testów.
    *   Możliwość zapisu notatek do pliku `*.txt`.

### Węzeł Detektora (`detector_node`)
Węzeł backendowy, który zarządza bezpośrednią komunikacją ze sprzętem.

*   Udostępnia serwis ROS2 `/detector_command` do przyjmowania komend z GUI.
*   Publikuje dane pomiarowe z detektora na topiku `/detector_data`.
*   Zawiera sterownik (`DetectorDriver`) do niskopoziomowej komunikacji przez port szeregowy (RS-485), z obsługą pinu kierunku na platformach takich jak Raspberry Pi.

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
    git clone <adres-repozytorium> ros2_ws/src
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

---

## Uruchomienie (Docker)

### Wymagania
*   Docker
*   Docker Compose
*   Visual Studio Code z rozszerzeniem "Dev Containers"

### Kroki (Środowisko deweloperskie)

1.  Sklonuj repozytorium.
2.  Otwórz folder projektu (`ros2_ws`) w Visual Studio Code.
3.  VS Code automatycznie wykryje plik `.devcontainer/devcontainer.json`. Kliknij powiadomienie "Reopen in Container".
4.  Po zbudowaniu kontenera i zainstalowaniu zależności, otwórz terminal w VS Code i postępuj zgodnie z krokami 4-7 z sekcji Uruchomienie (Lokalne). Wszystkie komendy wykonujesz wewnątrz kontenera.


#### Aktualizacja środowiska

*   **Gdy zmieniasz kod źródłowy:** Musisz przebudować obraz i odtworzyć kontener:
    ```bash
    docker compose -f .devcontainer/docker-compose.yml build
    docker compose -f .devcontainer/docker-compose.yml up --force-recreate -d
    ```


Do wdrożenia produkcyjnego można użyć przygotowanego pliku `docker-compose.prod.yml`.

1.  **Zbuduj obraz produkcyjny:**
    ```bash
    docker compose -f docker/docker-compose.yml build
    ```

2. **Nadaj uprawnienia Dockerowi na wyświetlanie okienka graficznego**
    ```bash
    xhost +local:docker
    ```

3.  **Uruchom usługi:**
    ```bash
    docker compose -f docker/docker-compose.run.yml up
    ```

---

## Dokumentacja

Pełna dokumentacja kodu źródłowego, wygenerowana za pomocą Doxygen, jest dostępna online. Dokumentacja może być automatycznie budowana i publikowana, na przykład przy użyciu GitHub Pages.

**[Przejdź do dokumentacji](https://radekmijal.github.io/Detectro_ROS2_project/)**

Aby wygenerować dokumentację lokalnie, upewnij się, że masz zainstalowany Doxygen, a następnie wykonaj w głównym katalogu projektu (`ros2_ws`):
```bash
doxygen Doxyfile
```
Wygenerowana dokumentacja znajdzie się w katalogu `doc/html/`.

---

## Zrzuty Ekranu Aplikacji

### Zakładka "Panel Operatora"
*Panel*

### Zakładka "Parametry"
*Parametry*

### Zakładka "Wykres"
*Wykres*

### Zakładka "Notatki"
*Notatki*