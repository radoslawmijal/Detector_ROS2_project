import serial
import time

# Zaktualizowana funkcja liczenia sumy kontrolnej
# Precyzyjne odzwierciedlenie C++ (uint32_t, przesunięcia bitowe i maski)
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


def send_measurement_frame(ser):
    # Przygotowanie danych pomiarowych (8 bajtów dla komendy 0x57)
    payload = [10, 20, 30, 40, 50, 60, 70, 80]
    
    # Budowanie nagłówka: START_BYTE (0x3A), ADR (0xFF), CMD (0x57)
    header = [0x3A, 0xFF, 0x57]
    
    # Łączymy nagłówek z danymi (aby suma była liczona z całości)
    frame_to_checksum = header + payload
    
    # Obliczanie sumy
    crc = calculate_checksum(frame_to_checksum)
    
    # Rozbicie CRC na dolny i górny bajt (zgodnie z Little Endian)
    crc_low = crc & 0xFF
    crc_high = (crc >> 8) & 0xFF
    
    full_frame = bytes(frame_to_checksum + [crc_low, crc_high])
    
    print(f"[DETEKTOR] Wysyłam pomiar: {full_frame.hex().upper()}")
    ser.write(full_frame)


def main():
    # Pamiętaj, aby C++ słuchał na /tmp/ttyV0
    port = '/tmp/ttyV1' 
    print(f"[DETEKTOR] Uruchamianie symulatora na porcie {port}...")
    
    try:
        ser = serial.Serial(port, 115200, timeout=0)
    except Exception as e:
        print(f"Błąd otwarcia portu: {e}")
        return

    print("[DETEKTOR] Oczekiwanie na komendy z aplikacji C++...")
    
    buffer = bytearray()
    is_running = False
    last_measurement_time = time.time()
    
    try:
        while True:
            # 1. Zbieranie bajtów
            if ser.in_waiting > 0:
                incoming_bytes = ser.read(ser.in_waiting)
                buffer.extend(incoming_bytes)
                
            # 2. Oczyszczanie ze śmieci przed bitem startu
            while len(buffer) > 0 and buffer[0] != 0x3A:
                buffer.pop(0)
                
            # 3. Analiza komendy
            if len(buffer) >= 5:
                addr = buffer[1]
                cmd = buffer[2]
                
                # Tylko START i STOP (5 bajtów całkowitej długości ramki bez danych)
                if cmd in [0x53, 0x48]: 
                    frame = buffer[:5]
                    print(f"\n[DETEKTOR] Odebrano ramkę komendy: {frame.hex().upper()}")
                    
                    # Liczymy lokalnie sumę dla weryfikacji
                    received_crc = frame[3] | (frame[4] << 8)
                    calculated_crc = calculate_checksum(frame[:3])
                    
                    if received_crc == calculated_crc:
                        if cmd == 0x53:
                            print("[DETEKTOR] -> Komenda START! (CRC OK)")
                            is_running = True
                        elif cmd == 0x48:
                            print("[DETEKTOR] -> Komenda STOP! (CRC OK)")
                            is_running = False
                    else:
                        print(f"[DETEKTOR] -> Błąd CRC dla komendy! Odebrano: {hex(received_crc)}, Oczekiwano: {hex(calculated_crc)}")
                        
                    # Wycięcie obsłużonej ramki
                    buffer = buffer[5:]
                    
            # 4. Wysyłanie pomiarów
            if is_running and (time.time() - last_measurement_time >= 1.0):
                send_measurement_frame(ser)
                last_measurement_time = time.time()
                
            time.sleep(0.05)
            
    except KeyboardInterrupt:
        print("\nZamykanie symulatora.")
    finally:
        ser.close()

if __name__ == "__main__":
    main()
