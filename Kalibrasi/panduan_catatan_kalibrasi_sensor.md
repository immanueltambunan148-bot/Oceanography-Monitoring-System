# Calibration & Sensor Verification

Dokumen ini menjelaskan metode pembacaan, rumus konversi, serta prosedur kalibrasi untuk setiap sensor pada **Oceanography Monitoring Station (ESP32 Buoy)**.

## 1. Sensor pH Analog (ADC 12-bit)

Saat ini *firmware* **Version 1.6** mencatat tegangan mentah (*raw voltage*) pada pin `GPIO 34` agar nilai kalibrasi dapat diolah secara fleksibel di spreadsheet maupun perangkat lunak analisis.

- **Resolusi ADC ESP32:** 12-bit ($0 - 4095$)
- **Tegangan Referensi:** $3.3\ \text{V}$ (dengan atenuasi `ADC_11db`)
- **Rumus Tegangan di Kode:**
  $$V_{\text{pH}} = \left(\frac{\text{ADC}_{\text{raw}}}{4095}\right) \times 3.3$$

### Prosedur Kalibrasi 2-Titik / 3-Titik
1. Siapkan larutan *buffer* standar pH: **pH 4.00**, **pH 6.86 (atau 7.00)**, dan **pH 9.18 (atau 10.00)**.
2. Celupkan *probe* pH ke masing-masing larutan (bilas dengan akuades dan keringkan dengan tisu di antara perpindahan larutan).
3. Catat nilai tegangan rata-rata (`PHVoltage`) yang terbaca di Serial Monitor atau Google Sheets setelah angka stabil ($\pm 1\text{–}2$ menit).
4. Hitung persamaan regresi linear antara tegangan ($V$) dan nilai pH:
   $$\text{pH} = m \cdot V_{\text{pH}} + c$$
   dengan $m$ adalah kemiringan (*slope*) dan $c$ adalah *intercept*.

| Larutan Buffer | Nilai pH Standar | Tegangan Terukur ($V_{\text{pH}}$) | Tanggal Uji |
| :--- | :-: | :-: | :--- |
| Asam | 4.00 | *[Isi hasil ukur]* V | *[YYYY-MM-DD]* |
| Netral | 6.86 / 7.00 | *[Isi hasil ukur]* V | *[YYYY-MM-DD]* |
| Basa | 9.18 / 10.00 | *[Isi hasil ukur]* V | *[YYYY-MM-DD]* |

## 2. Sensor Suhu Air (DS18B20)

Sensor digital DS18B20 sudah terkalibrasi dari pabrik dengan akurasi standar $\pm 0.5\ ^\circ\text{C}$ pada rentang $-10\ ^\circ\text{C}$ hingga $+85\ ^\circ\text{C}$.

- **Metode Verifikasi:** Bandingkan pembacaan `WaterTemp` dengan termometer air raksa/digital standar di dalam wadah air yang sama selama 3–5 menit.
- **Koreksi Offset (jika diperlukan):**
  $$T_{\text{kalibrasi}} = T_{\text{sensor}} + \Delta T$$
  dengan $\Delta T = T_{\text{referensi}} - T_{\text{sensor}}$.
- **Catatan Pemasangan:** Jika muncul nilai `nan` atau `-127.00`, periksa sambungan kabel data ke `GPIO 4` serta resistor *pull-up* $4.7\ \text{k}\Omega$ antara jalur **Data** dan **VCC (3.3V)**.

## 3. Sensor Atmosfer (AHT20 & BMP280)

- **AHT20 (Suhu & Kelembapan Udara):** Sensor digital terkalibrasi pabrik (akurasi suhu $\pm 0.3\ ^\circ\text{C}$, kelembapan $\pm 2\%\ \text{RH}$). Verifikasi dilakukan dengan membandingkan hasil terhadap *hygrometer*/*thermometer* ruangan standar.
- **BMP280 (Tekanan Atmosfer):** Nilai tekanan dibaca dalam satuan Pascal ($\text{Pa}$) lalu dikonversi ke hektopaskal ($\text{hPa}$):
  $$P_{\text{hPa}} = \frac{P_{\text{Pa}}}{100.0}$$
  Nilai normal di permukaan laut berkisar sekitar $1008 - 1015\ \text{hPa}$.

## 4. GPS (NEO-M8N) & RTC (DS3231)

- **GPS NEO-M8N:** Pengujian *fix* posisi harus dilakukan di ruang terbuka (*outdoor*) dengan pandangan langsung ke langit. Nilai `0.000000` menandakan modul belum mendapatkan *lock* satelit.
- **RTC DS3231:** Pada konfigurasi **Google Sheets (Version 1.6)**, penanda waktu utama yang dicatat ke spreadsheet menggunakan **waktu server Google (`Asia/Jakarta` / WIB)** melalui Google Apps Script agar selalu sinkron, sementara RTC DS3231 tetap berfungsi sebagai penanda waktu lokal untuk pencatatan offline di Micro SD (`/ocean_data.csv`).