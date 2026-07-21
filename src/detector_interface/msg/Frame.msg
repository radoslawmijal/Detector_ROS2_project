# Reprezentuje pojedynczą ramkę danych z detektora lub błąd odczytu

# Flaga informująca, czy dane poniżej są poprawne
bool is_valid

# Wypełniane tylko gdy is_valid = true
uint8 adrr
uint8 command
uint16[] data_bytes

# Wypełniane tylko gdy is_valid = false
string error_msg