/**
 * @file detector_driver.hpp
 * @brief Definicja klasy DetectorDriver, odpowiedzialnej za niskopoziomową komunikację z detektorem PWM przez port szeregowy.
 */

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
 * Reprezentuje pojedynczą ramkę danych odebraną z lub wysłaną do urządzenia.
 */
struct DetectorData {
    /** @brief Flaga poprawności ramki (sprawdzona suma kontrolna i długość). */
    bool is_valid = false;
    /** @brief Adres panelu docelowego (48 dla P1, 49 dla P2, 50 dla P3, 255 dla wszystkich). */
    uint8_t adrr = 0;
    /** @brief Kod komendy zgodny z protokołem komunikacyjnym. */
    uint8_t command = 0;
    /** @brief Wektor 16-bitowych słów danych; rozmiar zależy od komendy. */
    std::vector<uint16_t> data_bytes;
    /** @brief Obliczona lub odczytana 16-bitowa suma kontrolna. */
    uint16_t check_sum = 0;
    /** @brief Komunikat o błędzie w przypadku, gdy is_valid == false. */
    std::string error_msg = "";
};

/**
 * @class DetectorDriver
 * @brief Klasa odpowiadająca za obsługę komunikacji pomiędzy jednostką obliczeniową, a wykrywaczem, w standardzie RS-485.
 */
class DetectorDriver {
public:
    /**
    * @brief Konstruktor sterownika.
    * @param port Nazwa portu szeregowego (np. "/dev/ttyUSB0").
    * @param baudrate Szybkość transmisji (np. 115200).
    * @param use_direction_pin Czy używać pinu GPIO do sterowania kierunkiem transmisji RS-485.
    * @param gpio_chip Nazwa chipu GPIO (np. "gpiochip0").
    * @param direction_pin_line Numer linii pinu GPIO sterującego kierunkiem.
    */
    DetectorDriver(const std::string& port, uint32_t baudrate, bool use_direction_pin, const std::string& gpio_chip, int direction_pin_line);
    /**
     * @brief Destruktor sterownika.
     */
    ~DetectorDriver();

    /**
     * @brief Funkcja otwierająca port szeregowy.
     * @return true, jeśli połączenie zostało pomyślnie nawiązane, w przeciwnym razie false.
     */
    bool connect();
    /**
     * @brief Funkcja zamykająca port szeregowy.
     */
    void disconnect();
    /**
     * @brief Funkcja sprawdzająca, czy port jest otwarty.
     * @return true, jeśli port jest otwarty i gotowy do komunikacji.
     */
    bool isConnected() const { return serial_port_.isOpen(); }
    /**
     * @brief Funkcja wysyłająca komendę do wykrywacza.
     * Buduje i wysyła ramkę danych przez port szeregowy bez oczekiwania na odpowiedź.
     * @param adrr Adres panelu docelowego.
     * @param command Kod komendy do wysłania.
     * @param data_bytes Wektor 8-bitowych bajtów danych dołączonych do komendy.
     */
    void sendCommand(uint8_t adrr, uint8_t command, const std::vector<uint8_t>& data_bytes);

    /**
     * @brief Funkcja do wysłania komendy do wykrywacza oraz oczekiwanie na odpowiedź zwrotną.
     * Wysyła komendę i blokuje wykonanie do momentu otrzymania pełnej ramki odpowiedzi lub upłynięcia czasu oczekiwania.
     * @param adrr Adres panelu docelowego.
     * @param command Kod komendy do wysłania.
     * @param data_bytes Wektor 8-bitowych bajtów danych dołączonych do komendy.
     * @param timeout_ms Czas oczekiwania na odpowiedź w milisekundach.
     * @return Struktura DetectorData zawierająca sparsowaną odpowiedź. Pole `is_valid` będzie `false` w przypadku błędu lub timeoutu.
     */
    DetectorData sendCommandAndWaitForResponse(uint8_t adrr, uint8_t command, const std::vector<uint8_t>& data_bytes, int timeout_ms);
    /**
     * @brief Funkcja czytająca ramkę danych z wykrywacza.
     * Próbuje odczytać i sparsować jedną ramkę danych z bufora portu szeregowego.
     * @return Struktura DetectorData z odczytanymi danymi. Pole `is_valid` będzie `false`, jeśli w buforze nie ma pełnej ramki.
     */
    DetectorData readData();

private:
    /**
     * @brief Funkcja obliczająca sumę kontrolną ramki danych.
     * @param frame_part Wektor bajtów, dla których ma być obliczona suma kontrolna.
     * @return 16-bitowa suma kontrolna.
     */
    uint16_t calculateChecksum(const std::vector<uint8_t>& frame_part);
    /**
     * @brief Funkcja zwracająca długość danych w bajtach, dla konkretnej komendy.
     * @param command Kod komendy, dla której sprawdzana jest oczekiwana długość danych.
     * @return Oczekiwana liczba bajtów danych dla danej komendy lub -1, jeśli komenda jest nieznana.
     */
    int getExpectedDataLength(uint8_t command);
    /**
     * @brief Funkcja parsująca ramkę danych z wewnętrznego bufora.
     * Wyszukuje znacznik początku ramki, odczytuje nagłówek, dane i sumę kontrolną, a następnie waliduje ramkę.
     * @param buffer Referencja do wektora bajtów (bufora), z którego odczytywane są dane. Przetworzone bajty są usuwane z bufora.
     * @return Struktura DetectorData reprezentująca sparsowaną ramkę.
     */
    DetectorData parseFrame(std::vector<uint8_t>& buffer);

    /** @brief Nazwa portu szeregowego (np. "/dev/ttyUSB0"). */
    std::string port_name_;
    /** @brief Obiekt portu szeregowego z biblioteki `serial`. */
    serial::Serial serial_port_;
    /** @brief Szybkość transmisji w bodach. */
    uint32_t baudrate_;
    /** @brief Mutex zapewniający wyłączny dostęp do portu szeregowego z wielu wątków. */
    std::recursive_mutex serial_mutex_;
    /** @brief Bufor do przechowywania danych odczytanych z portu szeregowego. */
    std::vector<uint8_t> read_buffer_;

    /** @brief Flaga wskazująca, czy używać pinu GPIO do sterowania kierunkiem RS-485. */
    bool use_direction_pin_;
    /** @brief Nazwa chipu GPIO (np. "gpiochip0"). */
    std::string gpio_chip_name_;
    /** @brief Numer linii pinu GPIO używanego do sterowania kierunkiem. */
    int direction_pin_line_;
    /** @brief Obiekt chipu GPIO z biblioteki `gpiod`. */
    gpiod::chip chip_;
    /** @brief Obiekt linii GPIO z biblioteki `gpiod`. */
    gpiod::line direction_pin_;
};

#endif // DETECTOR_DRIVER_HPP