# Oceanography Monitoring Station (ESP32 Buoy)

Stasiun pemantau parameter oseanografi dan atmosfer permukaan berbasis **ESP32 DOIT DevKit V1** yang mencatat data ke **Micro SD** setiap 60 detik dan mengirim data secara *real-time* ke **Google Sheets** melalui Wi-Fi.

## Struktur Repository
```text
Oceanography-Monitoring-Buoy/
├── README.md
├── firmware/
│   └── ocean_buoy_v1_6.ino
├── google-apps-script/
│   └── Code.gs
└── data/
    └── sample_ocean_data.csv
```

## Pemetaan Pin (Pinout)
| Modul / Bus | Pin Modul | Pin ESP32 |
| :--- | :--- | :--- |
| **I2C (RTC, AHT20, BMP280)** | SDA / SCL | GPIO 21 / GPIO 22 |
| **SPI (Micro SD & LoRa)** | SCK / MISO / MOSI | GPIO 18 / GPIO 19 / GPIO 23 |
| **Micro SD** | CS | GPIO 13 |
| **LoRa SX1278** | CS / RST / DIO0 | GPIO 25 / GPIO 27 / GPIO 26 |
| **DS18B20** | Data | GPIO 4 |
| **Sensor pH** | Analog Out | GPIO 34 |
| **GPS NEO-M8N** | RX / TX | GPIO 16 / GPIO 17 |
| **SIM800L** | RX / TX | GPIO 32 / GPIO 33 |

## Cara Penggunaan
1. Buat Google Sheets baru dengan header kolom A1–H1:
   `Tanggal,Latitude,Longitude,Suhu atmosfer,Ph,Suhu air,Kelembapan,Tekanan atmosfer`
2. Pasang isi `google-apps-script/Code.gs` di **Extensions > Apps Script**, lalu **Deploy > New deployment > Web app** (*Execute as: Me*, *Who has access: Anyone*).
3. Buka `firmware/ocean_buoy_v1_6.ino` di Arduino IDE.
4. Ganti placeholder `YOUR_WIFI_SSID`, `YOUR_WIFI_PASSWORD`, dan `YOUR_GOOGLE_APPS_SCRIPT_URL`.
5. Pilih board **DOIT ESP32 DEVKIT V1**, lalu upload kode dan pantau via Serial Monitor (`115200 baud`).
