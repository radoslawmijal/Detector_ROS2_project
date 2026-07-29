## @namespace mock_detector
# @brief Skrypt symulujący wysyłanie oraz odbieranie danych na porcie szeregowym. 
#
# Skrypt działa na porcie o nazwie <b>/tmp/ttyV0</b> (port wirtualny). Drugi port szeregowy widnieje pod nazwą <b>/tmp/ttyV1</b> (port wirtualny).  

import serial
import time
import random

## @brief Funkcja obliczająca sumę kontrolną ramki danych.
# @param data - ramka danych, do obliczenia sumy kontrolnej
# @return Suma kontrolna w formacie uint16_t.
def calculate_checksum(data):
    crc = 0
    
    for byte in data:
        # Odpowiednik: crc = (unsigned char)(crc >> 8) | (crc << 8);
        high_byte = (crc >> 8) & 0xFF
        shifted_crc = (crc << 8) & 0xFFFFFFFF  # Symulacja uint32_t
        crc = high_byte | shifted_crc
        
        # Odpowiednik: crc ^= buffer[i];
        crc ^= byte
        
        # Odpowiednik: crc ^= (unsigned char)(crc & 0xFF) >> 4;
        crc ^= ((crc & 0xFF) >> 4)
        
        # Odpowiednik: crc ^= (crc << 8) << 4; (czyli przesunięcie o 12)
        crc ^= (crc << 12) & 0xFFFFFFFF
        
        # Odpowiednik: crc ^= ((crc & 0xFF) << 4) << 1; (czyli przesunięcie o 5)
        crc ^= ((crc & 0xFF) << 5) & 0xFFFFFFFF
        
    # Odpowiednik: return static_cast<uint16_t>(crc);
    return crc & 0xFFFF

## @brief Funkcja wysyłająca odpowiedź w formacie ramki danych.
# @param ser - port szeregowy
# @param cmd - numer komendy
# @param adrr - adres docelowy
# @param payload - dane wewnątrz ramki
def send_response_frame(ser, adrr, cmd, payload):
    """Wysyła ramkę odpowiedzi z danym payloadem."""
    header = [0x3A, adrr, cmd]
    frame_to_checksum = header + payload
    
    crc = calculate_checksum(frame_to_checksum)
    crc_low = crc & 0xFF
    crc_high = (crc >> 8) & 0xFF
    
    full_frame = bytes(frame_to_checksum + [crc_low, crc_high])
    
    print(f"[DETEKTOR] Wysyłam odpowiedź: {full_frame.hex().upper()}")
    ser.write(full_frame)

## @brief Funkcja wysyłająca ramkę pomiarową.
# @param ser - port szeregowy
# @param adrr - adres panelu
def send_measurement_frame(ser, adrr):
    """Wysyła ramkę pomiarową (komenda 0x57) dla danego adresu."""
    payload = []
    # Generuj 4 wartości uint16_t i spakuj je jako 8 bajtów (little-endian)
    for _ in range(4):
        val = random.randint(0, 2000)
        payload.append(val & 0xFF) # LSB
        payload.append((val >> 8) & 0xFF) # MSB
    send_response_frame(ser, adrr, 0x57, payload)

## @brief Funkcja zwracająca oczekiwaną długość danych dla przychodzącej komendy.
# @param command - numer komendy
# @return Ilość bajtów danych.
def get_expected_incoming_data_length(command):
    """Zwraca oczekiwaną długość danych dla przychodzącej komendy."""
    # Komendy bez danych od klienta
    if command in [0x53, 0x48]:
        return 0
    # Komendy z 3 bajtami danych (nowa czułość)
    if command in [0x47]:
        return 3
    # Komendy z 8 bajtami danych
    if command in [0x50, 0x70, 0x55, 0x75]:
        return 8
    if command in [0x4B]: # Domyślne parametry
        return 8
    return -1

## @brief Główna funkcja programu.
# Funkcja obsługująca łączenie się z portem szeregowym, odbiór komend oraz wysyłanie symulowanych danych pomiarowych i odpowiedzi.
def main():
    port = '/tmp/ttyV1' 
    print(f"[DETEKTOR] Uruchamianie symulatora na porcie {port}...")
    
    try:
        ser = serial.Serial(port, 115200, timeout=0.05)
    except Exception as e:
        print(f"Błąd otwarcia portu: {e}")
        return

    print("[DETEKTOR] Oczekiwanie na komendy z aplikacji C++...")
    
    buffer = bytearray()
    is_running = False
    last_measurement_time = time.time()
    panel_address_index = 0
    panel_addresses = [48, 49, 50]
    
    try:
        while True:
            # Zbieranie bajtów
            if ser.in_waiting > 0:
                incoming_bytes = ser.read(ser.in_waiting)
                buffer.extend(incoming_bytes)
                
            # Oczyszczanie ze śmieci przed bitem startu
            start_index = buffer.find(0x3A)
            if start_index == -1:
                # Jeśli nie ma startu, czyścimy bufor
                if len(buffer) > 0:
                    buffer.clear()
            elif start_index > 0:
                # Jeśli są śmieci przed startem, usuwamy je
                buffer = buffer[start_index:]

            # Analiza komendy
            if len(buffer) >= 3: # Mamy przynajmniej nagłówek (start, adr, cmd)
                cmd = buffer[2]
                data_len = get_expected_incoming_data_length(cmd)

                if data_len != -1:
                    expected_frame_len = 3 + data_len + 2 # header + data + crc
                    if len(buffer) >= expected_frame_len:
                        frame = buffer[:expected_frame_len]
                        request_adrr = frame[1]
                        data_to_checksum = frame[:-2]
                        
                        received_crc = frame[-2] | (frame[-1] << 8)
                        calculated_crc = calculate_checksum(data_to_checksum)

                        print(f"\n[DETEKTOR] Odebrano ramkę komendy: {bytes(frame).hex().upper()}")

                        if received_crc == calculated_crc:
                            payload = list(data_to_checksum[3:])
                            if cmd == 0x53: # START
                                print("[DETEKTOR] -> Komenda START! (CRC OK)")
                                is_running = True
                            elif cmd == 0x48: # STOP
                                print("[DETEKTOR] -> Komenda STOP! (CRC OK)")
                                is_running = False
                            elif cmd == 0x47: # SET SENSITIVITY
                                print(f"[DETEKTOR] -> Komenda SET SENSITIVITY! (CRC OK) Dane: {payload}")
                                # Odpowiadamy echem otrzymanych danych jako potwierdzenie
                                send_response_frame(ser, request_adrr, 0x47, payload)
                            elif cmd == 0x55: # GET PARAMS
                                print("[DETEKTOR] -> Komenda GET PARAMS! (CRC OK)")
                                example_params = [1, 2, 3, 4, 5, 6, 7, 8]
                                send_response_frame(ser, request_adrr, 0x55, example_params)
                            elif cmd == 0x50: # SET PARAMS
                                print(f"[DETEKTOR] -> Komenda SET PARAMS! (CRC OK) Dane: {payload}")
                                # Odpowiadamy echem otrzymanych danych jako potwierdzenie
                                send_response_frame(ser, request_adrr, 0x50, payload)
                            elif cmd == 0x4B: # DEFAULT PARAMS
                                print(f"[DETEKTOR] -> Komenda DEFAULT PARAMS! (CRC OK) Dane: {payload}")
                                # Odpowiadamy echem otrzymanych danych jako potwierdzenie
                                send_response_frame(ser, request_adrr, 0x4B, payload)
                        else:
                            print(f"[DETEKTOR] -> Błąd CRC! Odebrano: {hex(received_crc)}, Oczekiwano: {hex(calculated_crc)}")
                        
                        # Wycięcie obsłużonej ramki
                        buffer = buffer[expected_frame_len:]
                else:
                    # Nieznana komenda, traktujemy jako błąd i szukamy następnego startu
                    print(f"[DETEKTOR] Nieznana komenda: {hex(cmd)}. Odrzucam bajt startowy.")
                    buffer.pop(0)
                    
            # Wysyłanie pomiarów
            # Wysyłamy dane dla jednego panelu co ~20ms.
            # Przy 3 panelach, każdy jest aktualizowany co ~60ms (~16.7 Hz).
            # Całkowita częstotliwość wysyłania ramek to ~50 Hz.
            if is_running and (time.time() - last_measurement_time >= 0.02):
                current_address = panel_addresses[panel_address_index]
                send_measurement_frame(ser, current_address)
                panel_address_index = (panel_address_index + 1) % len(panel_addresses)
                last_measurement_time = time.time()
                
            time.sleep(0.01)
            
    except KeyboardInterrupt:
        print("\nZamykanie symulatora.")
    finally:
        ser.close()

if __name__ == "__main__":
    main()
