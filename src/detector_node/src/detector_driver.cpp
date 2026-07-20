    #include "detector_node/detector_driver.hpp"

    #define CONNECTION_TIMEOUT_MS 1000
    #define FRAME_START_BYTE 0x3A

    DetectorDriver::DetectorDriver(const std::string& port, uint32_t baudrate)
        : port_name_(port), baudrate_(baudrate) {}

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

        return serial_port_.isOpen();
    }

    void DetectorDriver::disconnect() {
        if (serial_port_.isOpen()) {
            serial_port_.close();
        }
    }

    DetectorData DetectorDriver::readData() {
        // Mutex do ochrony danych
        std::lock_guard<std::recursive_mutex> lock(serial_mutex_);

        DetectorData data;
        data.is_valid = false;

        // Sprawdzamy, czy port jest otwarty
        if (!serial_port_.isOpen()) {
            data.error_msg = "Port szeregowy jest zamknięty!";
            return data;
        }

        // Jeśli nie ma danych, po prostu cicho wracamy
        if (serial_port_.available() == 0) {
            data.error_msg = "EMPTY"; // Ustawiamy specjalną flagę
            return data;
        }

        // Odczyt danych z portu szeregowego
        std::vector<uint8_t> buffer;
        serial_port_.read(buffer, serial_port_.available());

        // Parsowanie odebranych danych
        return parseFrame(buffer);
    }

    // Wysyła komendę do urządzenia
    void DetectorDriver::sendCommand(uint8_t adrr, uint8_t command, const std::vector<uint8_t>& data_bytes) {
        std::lock_guard<std::recursive_mutex> lock(serial_mutex_);

        // Tworzenie ramki do wysłania
        std::vector<uint8_t> frame;
        frame.push_back(FRAME_START_BYTE);
        frame.push_back(adrr);
        frame.push_back(command);
        if(data_bytes.size() > 0){
            frame.insert(frame.end(), data_bytes.begin(), data_bytes.end());
        }

        // Obliczanie sumy kontrolnej
        uint16_t checksum = calculateChecksum(frame, frame.size());
        frame.push_back(static_cast<uint8_t>(checksum & 0xFF));         // dolny bajt sumy kontrolnej
        frame.push_back(static_cast<uint8_t>((checksum >> 8) & 0xFF));  // górny bajt sumy kontrolnej
        
        // Czyszczenie bufora wejściowego przed wysłaniem komendy
        serial_port_.flushInput();

        // Wysyłanie ramki (wymagane dodanie opóźnienia)
        for (const auto& byte : frame) {
            serial_port_.write(&byte, 1);
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        return;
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

    uint16_t DetectorDriver::calculateChecksum(const std::vector<uint8_t>& buffer, const int dataSize) {

        uint32_t crc = 0;

        // Pętla po wszystkich bajtach w buforze
        // Algorytm wyliczania crc
        for (int i = 0; i < dataSize; i++) {
            crc = (unsigned char)(crc >> 8) | (crc << 8);
            crc ^= buffer[i];
            crc ^= (unsigned char)(crc & 0xFF) >> 4;
            crc ^= (crc << 8) << 4;
            crc ^= ((crc & 0xFF) << 4) << 1;
        }
        return static_cast<uint16_t>(crc);
    }

    size_t DetectorDriver::getExpectedDataLength(uint8_t command) {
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
            return 0; 
    }
}

DetectorData DetectorDriver::parseFrame(const std::vector<uint8_t>& buffer) {
    DetectorData result;
    result.is_valid = false;

    // Szukanie bitu startowego
    auto start_byte = std::find(buffer.begin(), buffer.end(), FRAME_START_BYTE);
    if (start_byte == buffer.end()){
        result.error_msg = "Brak bitu startowego w buforze";
        return result;
    }

    size_t start_index = std::distance(buffer.begin(), start_byte);

    // Minimalna ramka: ':' + ADR + CMD + 2xCRC = 5 bajtów
    if(buffer.size() - start_index < 5) {
        result.error_msg = "Za mało danych w buforze (min. 5 bajtów)";
        return result;
    }

    // Wpisanie danych do struktury
    result.adrr = buffer[start_index + 1];          
    result.command = buffer[start_index + 2];

    size_t data_length = getExpectedDataLength(result.command);
    size_t expected_frame_length = 3 + data_length + 2; 
    
    if (buffer.size() - start_index < expected_frame_length) {
        result.error_msg = "Niepoprawna długość ramki (spływają dane)";
        return result;
    }

    // Kopiowanie bajtów danych z ramki
    if (data_length > 0) {
        result.data_bytes.assign(
            buffer.begin() + start_index + 3,
            buffer.begin() + start_index + 3 + data_length
        );
    } else {
        result.data_bytes.clear(); // Zabezpieczenie dla 0 bajtów
    }

    // Dynamiczne indeksy sumy kontrolnej
    size_t crc_index = start_index + 3 + data_length;
    uint8_t crc_low = buffer[crc_index];
    uint8_t crc_high = buffer[crc_index + 1];
    result.check_sum = static_cast<uint16_t>(crc_low) | (static_cast<uint16_t>(crc_high) << 8);

    // Dynamiczny zakres dla obliczania sumy kontrolnej
    std::vector<uint8_t> checksum_buffer(
        buffer.begin() + start_index, 
        buffer.begin() + crc_index
    );  
    
    uint16_t calculated_checksum = calculateChecksum(checksum_buffer, checksum_buffer.size());

    // Weryfikacja poprawności ramki
    if (calculated_checksum == result.check_sum) {
        result.is_valid = true;
    } else {
        result.error_msg = "Niepoprawna suma kontrolna";
    }

    return result;
}
