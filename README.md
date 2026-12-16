# Arduino Adaptive Gas Detector (MQ-135 & I2C LCD)

Sistem pendeteksi kebocoran gas berbasis **Arduino Uno** menggunakan sensor **MQ-135**, layar **16x2 I2C LCD** dengan animasi ekspresi wajah interaktif, dan alarm **Buzzer** dua nada.

## Fitur Utama
- **Adaptive Baseline (EMA Filter):** Menyesuaikan ambang batas udara normal secara otomatis tanpa waktu tunggu kalibrasi, sehingga kebal terhadap fluktuasi tegangan daya (USB laptop maupun adaptor charger).
- **Deteksi Real-Time (0–100%):** Menampilkan persentase kadar gas, selisih kenaikan sinyal (`DELTA`), dan status kondisi (`AMAN`, `WASPADA`, `BAHAYA!`).
- **Visual & Audio Alert:** Animasi wajah ekspresif pada LCD 16x2 dan sirine buzzer dua frekuensi saat gas terdeteksi.
- **Diagnostik Mandiri:** Mendeteksi otomatis jika jalur sinyal `A0` terputus (`ERR PIN A0!`) dan mengirim log pembacaan ke Serial Monitor (`9600 baud`).

## Daftar Komponen
- 1x Arduino Uno R3
- 1x Sensor Gas MQ-135 (4-pin module)
- 1x LCD 16x2 + Modul I2C (`0x27`)
- 1x Active Buzzer 5V
- Breadboard & Kabel Jumper

## Konfigurasi Pin (Wiring)
| Komponen | Pin Komponen | Pin Arduino Uno |
| :--- | :--- | :--- |
| **Sensor MQ-135** | `VCC` | `5V` |
| | `GND` | `GND` |
| | `A0` | `A0` |
| **LCD 16x2 I2C** | `VCC` | `5V` |
| | `GND` | `GND` |
| | `SDA` | `A4` |
| | `SCL` | `A5` |
| **Buzzer** | `+` (Positif) | `D12` |
| | `-` (Negatif) | `GND` |
## Foto Rangkaian & Komponen
![Rangkaian Alat 1](images/1.jpeg)
![Rangkaian Alat 2](images/2.jpeg)
![Komponen 3](images/3.jpeg)
![Komponen 4](images/4.jpeg)
![Komponen 5](images/5.jpeg)
![Komponen 6](images/6.jpeg)
![Dokumentasi 7](images/7.jpeg)
![Dokumentasi 8](images/8.jpeg)