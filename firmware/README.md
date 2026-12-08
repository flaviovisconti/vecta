# Firmware VECTA

Sketch per Arduino IDE con il core ESP32 di Espressif. Gli sketch per la PCB v1 non usano librerie esterne: il sensore si legge con `Wire` e il LED con `neopixelWrite()`. Il firmware del prototipo usa la libreria Adafruit LSM6DS3.

| Cartella | Scheda | Contenuto |
|---|---|---|
| `vecta_firmware/` | PCB VECTA v1 (ESP32-C3) | firmware principale, diviso in moduli |
| `vecta_test_hw/` | PCB VECTA v1 (ESP32-C3) | test della scheda appena assemblata: sensore, LED, batteria, pulsanti |
| `prototipo/fitness_ai_firmware/` | ESP32 + LSM6DS3 su breadboard | primo prototipo: invia l'accelerazione via Bluetooth e la velocità si calcola nell'app |

## vecta_firmware

| File | Ruolo |
|---|---|
| `config.h` | pin, costanti e soglie: da qui si regola tutto |
| `imu_lsm6dsox.*` | driver del sensore LSM6DSOX con FIFO a 416 Hz e interrupt |
| `vbt_engine.*` | orientamento (filtro di Mahony), velocità verticale, azzeramento da fermo (ZUPT), rilevamento delle ripetizioni |
| `feedback_led.*` | LED di stato e colore in base alla perdita di velocità nella serie |
| `ble_link.*` | Bluetooth LE: dati live, pacchetto per ogni ripetizione, stato e comandi |

Per ogni ripetizione il firmware calcola la velocità media e di picco della fase concentrica, l'escursione, la durata e la perdita di velocità rispetto alla ripetizione migliore della serie.

**Impostazioni di Arduino IDE:** scheda "ESP32C3 Dev Module", USB CDC On Boot "Enabled", Serial Monitor a 115200 baud. Per caricare il programma tieni premuto il pulsante BOOT (SW2).

**Comandi dal Serial Monitor:** `z` nuova serie · `c` ricalibra · `d` flusso CSV completo per tarare l'algoritmo · `s` stato · `h` aiuto.
