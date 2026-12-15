<div align="right">
  <a href="README.md">🇬🇧 English</a> | <b>🇵🇱 Polski</b>
</div>

# System Detektora PWM (ROS2)

System oparty na ROS2 Jazzy do obsługi, konfiguracji i monitorowania sprzętowego detektora PWM podłączonego przez RS-485. Graficzny interfejs operatora (Qt6) pokazuje na żywo stan wszystkich 12 kanałów, wysyła komendy START/STOP, odczytuje i zapisuje parametry detektora, rysuje dane z kanałów na wykresie z eksportem do CSV oraz pozwala prowadzić notatki z testów. Symulator umożliwia pracę i testy bez sprzętu, a cały system można uruchomić lokalnie lub w Dockerze.

## Zrzuty ekranu

### Zakładka „Panel Operatorski”
![Panel Operatorski](images/Panel_Operatorski.png)

### Zakładka „Parametry”
![Parametry](images/Parametry.png)

### Zakładka „Wykres”
![Wykres](images/Wykres.png)

### Zakładka „Notatki”
![Notatki](images/Notatki.png)
