# Bill of Materials (BOM)

Dokumen ini memuat daftar komponen perangkat keras, fungsi, spesifikasi singkat, serta estimasi kebutuhan untuk membangun **Oceanography Monitoring Station (ESP32 Buoy)**.

## 1. Daftar Komponen Utama

| No | Nama Komponen | Jumlah | Fungsi Utama | Antarmuka / Bus | Estimasi Harga (IDR) |
| :-: | :--- | :-: | :--- | :--- | :--- |
| 1 | **ESP32 DOIT DevKit V1** (30/38 pin) | 1 | Mikrokontroler utama, Wi-Fi & pemrosesan data | Wi-Fi, I2C, SPI, UART, ADC | Rp60.000 – Rp85.000 |
| 2 | **Sensor Suhu Air DS18B20** (Waterproof Probe) | 1 | Mengukur suhu permukaan air laut/perairan | OneWire (GPIO 4) | Rp20.000 – Rp35.000 |
| 3 | **Modul Sensor pH Analog** (Board + Probe) | 1 | Mengukur tegangan analog untuk konversi nilai pH air | Analog ADC (GPIO 34) | Rp250.000 – Rp350.000 |
| 4 | **Modul AHT20 + BMP280** (2-in-1 / Terpisah) | 1 | Mengukur suhu udara, kelembapan, & tekanan atmosfer | I2C (GPIO 21, 22) | Rp25.000 – Rp45.000 |
| 5 | **Modul GPS NEO-M8N** + Antena | 1 | Mencatat koordinat lokasi (`Latitude`, `Longitude`) | UART2 (GPIO 16, 17) | Rp120.000 – Rp180.000 |
| 6 | **Modul RTC DS3231** + Baterai Koin CR2032 | 1 | Penanda waktu (*timestamp*) lokal saat offline | I2C (GPIO 21, 22) | Rp25.000 – Rp40.000 |
| 7 | **Modul Micro SD Card Adapter** + Micro SD | 1 | Penyimpanan data lokal cadangan (`.csv`) | SPI (CS: GPIO 13) | Rp15.000 – Rp30.000 *(modul saja)* |
| 8 | **Modul LoRa SX1278 (433 MHz)** + Antena | 1 | Transceiver radio jarak jauh (opsional/cadangan) | SPI (CS: 25, RST: 27, DIO0: 26) | Rp65.000 – Rp95.000 |
| 9 | **Modul GSM/GPRS SIM800L** + Antena | 1 | Komunikasi seluler 2G (opsional/cadangan) | UART1 (GPIO 32, 33) | Rp55.000 – Rp85.000 |

## 2. Komponen Pendukung & Perakitan

| No | Nama Komponen | Jumlah | Fungsi |
| :-: | :--- | :-: | :--- |
| 1 | **Resistor $4.7\ \text{k}\Omega$** | 1 | Resistor *pull-up* untuk jalur data sensor DS18B20 |
| 2 | **Catu Daya (Baterai Li-Ion / Power Bank / Step-down)** | 1 set | Sumber daya ESP32 (5V/3.3V) & daya terpisah untuk SIM800L (3.7V–4.2V, maks. 2A) |
| 3 | **Breadboard / PCB Lubang & Kabel Jumper** | 1 set | Jalur distribusi daya dan sinyal antar modul |
| 4 | **Enclosure / Box Kedap Air (IP65/IP67)** | 1 | Melindungi rangkaian elektronik dari cipratan air dan kelembapan |

## 3. Catatan Perubahan Desain (Design Log)

- **MPU6050 (Accelerometer/Gyroscope):** Dihapus permanen pada revisi terbaru untuk menyederhanakan rangkaian dan menghindari potensi konflik alamat/stabilitas pada bus I2C.
- **LCD I2C (16x2 / 20x4):** Dihapus untuk mengurangi konsumsi daya baterai dan menghindari konflik pada bus I2C. Monitoring kini dilakukan secara nirkabel langsung melalui **Google Sheets (Wi-Fi)**.