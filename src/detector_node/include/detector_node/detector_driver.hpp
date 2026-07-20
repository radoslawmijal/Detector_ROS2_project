#ifndef DETECTOR_DRIVER_HPP
#define DETECTOR_DRIVER_HPP

#include <serial/serial.h>

#include <string>
#include <vector>
#include <cstdint>
#include <iostream>
#include <algorithm>
#include <thread>
#include <chrono>
#include <mutex>

struct DetectorData {
    bool is_valid = false;                      // sprawdzanie poprawnosci wiadomosci
    uint8_t adrr = 0;                           // 0,1,2,255(wszystkie) - numer kanału (ASCII)
    uint8_t command = 0;                        // patrz w dokumentacji (ASCII)
    std::vector<uint8_t> data_bytes = {0,0,0,0,0,0,0,0};    // wartość odczytana z kanału (8 bajtów)
    uint16_t check_sum = 0;                     // suma kontrolna (binary)
    std::string error_msg = "";                  // komunikat o błędzie
};

class DetectorDriver {
public:
    DetectorDriver(const std::string& port, uint32_t baudrate);
    ~DetectorDriver();

    bool connect();
    void disconnect();
    bool isConnected() const { return serial_port_.isOpen(); }
    void sendCommand(uint8_t adrr, uint8_t command, const std::vector<uint8_t>& data_bytes);

    DetectorData sendCommandAndWaitForResponse(uint8_t adrr, uint8_t command, const std::vector<uint8_t>& data_bytes, int timeout_ms);
    DetectorData readData();

private:
    std::string port_name_;
    serial::Serial serial_port_;
    uint32_t baudrate_;
    std::recursive_mutex serial_mutex_;

    // Funkcje pomocnicze
    uint16_t calculateChecksum(const std::vector<uint8_t>& buffer, const int dataSize);
    size_t getExpectedDataLength(uint8_t command);
    DetectorData parseFrame(const std::vector<uint8_t>& buffer);
};

#endif // DETECTOR_DRIVER_HPP