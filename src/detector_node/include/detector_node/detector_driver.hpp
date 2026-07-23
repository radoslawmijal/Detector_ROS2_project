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
#include <gpiod.hpp>

/**
 * @brief Struktura danych z detektora.
 * @param is_valid - czy dana jest poprawna (ilośc bajtów/suma kontrolna).
 * @param adrr - adres panelu, do którego wysyłana jest komenda.
 * @param command - numer komendy.
 * @param data_bytes - wektor bajtów danych; rozmiar zależy od komendy.
 * @param check_sum - suma kontrolna.
 * @param error_msg - ewentualny komunikat o błędzie.
 */
struct DetectorData {
    bool is_valid = false;                       // sprawdzanie poprawnosci wiadomosci
    uint8_t adrr = 0;                            // 0,1,2,255(wszystkie) - numer kanału (ASCII)
    uint8_t command = 0;                         // patrz w dokumentacji (ASCII)
    std::vector<uint16_t> data_bytes;            // Wektor bajtów danych; rozmiar zależy od komendy.
    uint16_t check_sum = 0;                      // suma kontrolna (binary)
    std::string error_msg = "";                  // komunikat o błędzie
};

/**
 * @class DetectorDriver
 * @brief Klasa odpowiadająca za obsługę komunikacji pomiędzy jednostką obliczeniową, a wykrywaczem, w standardzie RS-485.
 */
class DetectorDriver {
public:
    /**
    * @brief Konstruktor sterownika.
    * @param port - nazwa portu szeregowego
    * @param baudrate - szybkość transmisji
    * @param use_direction_pin - czy używać pinu direction
    * @param gpio_chip - nazwa chipu GPIO
    * @param direction_pin_line - numer linii pinu direction
    */
    DetectorDriver(const std::string& port, uint32_t baudrate, bool use_direction_pin, const std::string& gpio_chip, int direction_pin_line);
    /**
     * @brief Destruktor sterownika.
     */
    ~DetectorDriver();

    /**
     * @brief Funkcja otwierająca port szeregowy.
     * @return Sukces otwarcia portu.
     */
    bool connect();
    /**
     * @brief Funkcja zamykająca port szeregowy.
     */
    void disconnect();
    /**
     * @brief Funkcja sprawdzająca, czy port jest otwarty.
     * @return Status otwarcia portu.
     */
    bool isConnected() const { return serial_port_.isOpen(); }
    /**
     * @brief Funkcja wysyłająca komendę do wykrywacza.
     * @param adrr - adres panelu 
     * @param command - numer komendy
     * @param data_bytes - bajty danych, jeśli są potrzebne do komendy
     */
    void sendCommand(uint8_t adrr, uint8_t command, const std::vector<uint8_t>& data_bytes);

    /**
     * @brief Funkcja do wysłania komendy do wykrywacza oraz oczekiwanie na odpowiedź zwrotną.
     * @param adrr - adres panelu
     * @param command - numer komendy
     * @param data_bytes - bajty danych, jeśli są potrzebne do komendy
     * @param timeout_ms - czas oczekiwania na odpowiedź w milisekundach
     * @return Odpowiedź od wykrywacza, w formacie DetectorData.
     */
    DetectorData sendCommandAndWaitForResponse(uint8_t adrr, uint8_t command, const std::vector<uint8_t>& data_bytes, int timeout_ms);
    /**
     * @brief Funkcja czytająca ramkę danych z wykrywacza.
     * @return Odpowiedź od wykrywacza, w formacie DetectorData.
     */
    DetectorData readData();

private:
    /**
     * @brief Funkcja obliczająca sumę kontrolną ramki danych.
     * @param frame_part - część ramki do obliczenia sumy kontrolnej
     * @return Suma kontrolna zapisana na dwóch bajtach. 
     */
    uint16_t calculateChecksum(const std::vector<uint8_t>& frame_part);
    /**
     * @brief Funkcja zwracająca długość danych w bajtach, dla konkretnej komendy.
     * @param command - komenda do wykrywacza
     * @return Ilość danych w bajtach lub -1 dla nieznanej komendy.
     */
    int getExpectedDataLength(uint8_t command);
    /**
     * @brief Funkcja parsująca ramkę danych z wewnętrznego bufora.
     * @param buffer - bufor danych do sparsowania
     * @return Ramka danych w strukturze DetectorData.
     */
    DetectorData parseFrame(std::vector<uint8_t>& buffer);

    // Pola klasy dla portu szeregowego
    std::string port_name_;
    serial::Serial serial_port_;
    uint32_t baudrate_;
    std::recursive_mutex serial_mutex_;
    std::vector<uint8_t> read_buffer_;

    // Pola klasy dla obsługi RPi
    bool use_direction_pin_;
    std::string gpio_chip_name_;
    int direction_pin_line_;
    gpiod::chip chip_;
    gpiod::line direction_pin_;
};

#endif // DETECTOR_DRIVER_HPP