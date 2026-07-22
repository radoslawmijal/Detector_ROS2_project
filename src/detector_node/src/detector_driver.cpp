#include "detector_node/detector_driver.hpp"

static constexpr uint32_t CONNECTION_TIMEOUT_MS = 1000;
static constexpr uint8_t FRAME_START_BYTE = 0x3A;

DetectorDriver::DetectorDriver(const std::string& port, uint32_t baudrate, bool use_direction_pin, const std::string& gpio_chip, int direction_pin_line)
    : port_name_(port), 
      baudrate_(baudrate),
      use_direction_pin_(use_direction_pin),
      gpio_chip_name_(gpio_chip),
      direction_pin_line_(direction_pin_line) {}
      
    DetectorDriver::~DetectorDriver() {
        disconnect();
    }

    bool DetectorDriver::connect() {
        // Ustawianie parametrów portu
        serial_port_.setPort(port_name_);
        serial_port_.setBaudrate(baudrate_);
        serial::Timeout timeout = serial::Timeout::simpleTimeout(CONNECTION_TIMEOUT_MS);
        serial_port_.setTimeout(timeout);

        // Otwieranie portu
        try {
            serial_port_.open();
        } catch (const std::exception& e) {
            std::cerr << "Błąd otwarcia portu szeregowego: " << e.what() << std::endl;
            return false;
        }

        // Konfiguracja pinu direction, jeśli używamy RPi
        if (use_direction_pin_) {
            try {
                // Otwórz chip GPIO
                chip_.open(gpio_chip_name_);
                // Pobierz linię (pin)
                direction_pin_ = chip_.get_line(direction_pin_line_);
                // Zarezerwuj linię jako wyjście, podając nazwę konsumenta.
                // Stan początkowy '0' (niski) oznacza tryb odbioru (RX).
                direction_pin_.request({"detector_node", gpiod::line_request::DIRECTION_OUTPUT, 0}, 0);
                std::cout << "Pomyślnie skonfigurowano pin kierunku GPIO." << std::endl;
            } catch (const std::exception& e) {
                std::cerr << "Błąd konfiguracji pinu kierunku GPIO: " << e.what() << std::endl;
                // Jeśli GPIO zawiodło, zamknij otwarty wcześniej port szeregowy
                if (serial_port_.isOpen()) {
                    serial_port_.close();
                }
                return false;
            }
        }

        return serial_port_.isOpen();
    }

    void DetectorDriver::disconnect() {
        // Zwalnianie pinu direction
        if (use_direction_pin_ && direction_pin_.is_requested()) {
            direction_pin_.release();
        }
        // Zamknięcie portu szeregowego
        if (serial_port_.isOpen()) {
            serial_port_.close();
        }
    }

    DetectorData DetectorDriver::readData() {
        std::lock_guard<std::recursive_mutex> lock(serial_mutex_);

        if (!serial_port_.isOpen()) {
            DetectorData data;
            data.is_valid = false;
            data.error_msg = "Port szeregowy jest zamknięty!";
            return data;
        }

        // Odczytaj nowe dane i dołącz je do naszego wewnętrznego bufora
        size_t available = serial_port_.available();
        if (available > 0) {
            // Używamy tymczasowego wektora, aby uniknąć wielokrotnych realokacji read_buffer_
            std::vector<uint8_t> new_data(available);
            serial_port_.read(new_data, available);
            read_buffer_.insert(read_buffer_.end(), new_data.begin(), new_data.end());
        }

        // Spróbuj sparsować ramkę z naszego bufora. 
        // parseFrame usunie z bufora przetworzone dane (poprawne lub nie).
        return parseFrame(read_buffer_);
    }

    // Wysyła komendę do urządzenia
    void DetectorDriver::sendCommand(uint8_t adrr, uint8_t command, const std::vector<uint8_t>& data_bytes) {
        std::lock_guard<std::recursive_mutex> lock(serial_mutex_);

        if (command == 0x48) { // Specjalna obsługa komendy STOP
            std::cout << "[DetectorDriver] Otrzymano komendę STOP. Wysyłanie 20 razy." << std::endl;
            for (int i = 0; i < 20; ++i) {
                std::vector<uint8_t> frame;
                frame.push_back(FRAME_START_BYTE);
                frame.push_back(adrr);
                frame.push_back(command);
                // Komenda STOP nie ma danych, więc ignorujemy data_bytes

                // Obliczenie sumy kontrolnej
                uint16_t checksum = calculateChecksum(frame);
                frame.push_back(static_cast<uint8_t>(checksum & 0xFF));
                frame.push_back(static_cast<uint8_t>((checksum >> 8) & 0xFF));

                // Ustawienie pinu na write
                if (use_direction_pin_) {
                    direction_pin_.set_value(1);
                }
                serial_port_.flushInput();

                // Przesył bajtów
                for (const auto& byte : frame) {
                    serial_port_.write(&byte, 1);
                    std::this_thread::sleep_for(std::chrono::milliseconds(2));
                }

                // DO WERYFIKACJI
                if (use_direction_pin_) {
                    const auto bits_in_byte = 10;
                    const auto transmission_time_us = static_cast<long long>(1000000.0 * bits_in_byte / baudrate_);
                    std::this_thread::sleep_for(std::chrono::microseconds(transmission_time_us + 200));
                    direction_pin_.set_value(0);
                }

                // Opóźnienie wysyłu komendy
                if (i < 19) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                }
            }
            std::cout << "[DetectorDriver] Zakończono wysyłanie komend STOP." << std::endl;
        } else {
            // Tworzenie ramki danych
            std::vector<uint8_t> frame;
            frame.push_back(FRAME_START_BYTE);
            frame.push_back(adrr);
            frame.push_back(command);
            frame.insert(frame.end(), data_bytes.begin(), data_bytes.end());

            // Obliczanie sumy kontrolnej
            uint16_t checksum = calculateChecksum(frame);
            frame.push_back(static_cast<uint8_t>(checksum & 0xFF));
            frame.push_back(static_cast<uint8_t>((checksum >> 8) & 0xFF));
            
            // Ustawienie pinu na write
            if (use_direction_pin_) {
                direction_pin_.set_value(1);
            }
            serial_port_.flushInput();

            // Przesył danych
            for (const auto& byte : frame) {
                serial_port_.write(&byte, 1);
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }

            // DO WERYFIKACJI
            if (use_direction_pin_) {
                const auto bits_in_byte = 10;
                const auto transmission_time_us = static_cast<long long>(1000000.0 * bits_in_byte / baudrate_);
                std::this_thread::sleep_for(std::chrono::microseconds(transmission_time_us + 200));
                direction_pin_.set_value(0);
            }
        }
    }

    DetectorData DetectorDriver::sendCommandAndWaitForResponse(uint8_t adrr, uint8_t command, const std::vector<uint8_t>& data_bytes, int timeout_ms) {
        std::lock_guard<std::recursive_mutex> lock(serial_mutex_);

        // Wysłanie komendy
        sendCommand(adrr, command, data_bytes);

        // Czekanie na odpowiedź
        auto start_time = std::chrono::steady_clock::now();
        DetectorData response;

        while (std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start_time).count() < timeout_ms) {
            response = readData();
            if (response.is_valid && response.command == command) {
                return response;
            }
            // Krótka pauza, aby nie obciążać procesora
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        
        // Brak odpowiedzi
        response.is_valid = false;
        response.error_msg = "Timeout. Nie otrzymano odpowiedzi.";
        return response;
    }

    uint16_t DetectorDriver::calculateChecksum(const std::vector<uint8_t>& frame_part) {

        uint32_t crc = 0;

        // Pętla po wszystkich bajtach w buforze
        for (size_t i = 0; i < frame_part.size(); i++) {
            const auto& byte = frame_part[i];
            crc = (unsigned char)(crc >> 8) | (crc << 8);
            crc ^= byte;
            crc ^= (unsigned char)(crc & 0xFF) >> 4;
            crc ^= (crc << 8) << 4;
            crc ^= ((crc & 0xFF) << 4) << 1;
        }
        return static_cast<uint16_t>(crc);
    }

    int DetectorDriver::getExpectedDataLength(uint8_t command) {
    switch (command) {
        case 0x53: // Start 
        case 0x48: // Stop 
        case 0x5A: // Zapamiętanie 
        case 0x43: // Zerowanie wyjścia 
            return 0;
        case 0x47: // Wzmocnienia 
            return 1;
        case 0x57: // Pomiar 
        case 0x50: // Parametry Grupa 1 (ustaw) 
        case 0x55: // Parametry Grupa 1 (odczyt) 
        case 0x70: // Parametry Grupa 2 (ustaw) 
        case 0x75: // Parametry Grupa 2 (odczyt) 
        case 0x4B: // Parametry domyślne 
            return 8;
        default:
            return -1; // Zwracamy błąd dla nieznanej komendy
    }
}

DetectorData DetectorDriver::parseFrame(std::vector<uint8_t>& buffer) {
    DetectorData result;
    result.is_valid = false;

    // Szukaj początku ramki
    auto start_it = std::find(buffer.begin(), buffer.end(), FRAME_START_BYTE);
    if (start_it == buffer.end()) {
        // Czyszczenie bufora z ewentualnych świecie
        if (buffer.size() > 4096) buffer.clear();
        result.error_msg = "Brak danych w buforze";
        return result;
    }

    // Usuń śmieci przed bajtem startowym
    if (start_it != buffer.begin()) {
        buffer.erase(buffer.begin(), start_it);
    }

    // Sprawdź, czy mamy wystarczająco danych na minimalną ramkę (nagłówek + CRC)
    if (buffer.size() < 5) {
        result.error_msg = "Niekompletna ramka (za mało danych na nagłówek i CRC)";
        return result;
    }

    // Odczytaj komendę i oczekiwaną długość danych
    result.command = buffer[2];
    int data_length = getExpectedDataLength(result.command);

    // Obsługa nieznanej komendy
    if (data_length == -1) {
        result.error_msg = "Nieznana komenda";
        // Usuń błędny bajt startowy, aby w następnej iteracji szukać dalej
        buffer.erase(buffer.begin());
        return result;
    }

    size_t expected_frame_length = 3 + data_length + 2; // Nagłówek + Dane + CRC

    // Sprawdź, czy cała ramka jest już w buforze
    if (buffer.size() < expected_frame_length) {
        result.error_msg = "Niekompletna ramka (oczekiwanie na resztę danych)";
        return result; // Czekamy na więcej danych
    }

    // Mamy kompletną ramkę, przystępujemy do walidacji
    result.adrr = buffer[1];

    // Skopiuj bajty danych
    if (data_length > 0) {
        if (data_length % 2 != 0){
            result.error_msg = "Nieparzysta liczba bajtów danych dla wartości 16-bitowych";
            buffer.erase(buffer.begin(), buffer.begin() + expected_frame_length);
            return result;
        }
        result.data_bytes.clear();
        result.data_bytes.reserve(data_length / 2);
        for (int i = 0; i < data_length; i += 2) {
            uint16_t value = static_cast<uint16_t>(buffer[3 + i]) | (static_cast<uint16_t>(buffer[3 + i + 1]) << 8);
            result.data_bytes.push_back(value);
        }
    } else {
        result.data_bytes.clear();
    }
    // Weryfikuj sumę kontrolną
    size_t crc_index = 3 + data_length;
    result.check_sum = static_cast<uint16_t>(buffer[crc_index]) | (static_cast<uint16_t>(buffer[crc_index + 1]) << 8);

    std::vector<uint8_t> part_to_checksum(buffer.begin(), buffer.begin() + crc_index);
    uint16_t calculated_checksum = calculateChecksum(part_to_checksum);

    if (calculated_checksum == result.check_sum) {
        result.is_valid = true;
    } else {
        result.error_msg = "Niepoprawna suma kontrolna";
    }

    // Usuń przetworzoną ramkę z początku bufora
    buffer.erase(buffer.begin(), buffer.begin() + expected_frame_length);

    return result;
}
