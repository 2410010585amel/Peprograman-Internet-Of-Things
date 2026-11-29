cat << 'EOF' > ~/Documents/Peprograman-Internet-Of-Things/Challenge10_IoT/README.md
# Challenge Pertemuan 10: Sistem Kontrol Jarak Jauh dengan Node-RED + EMQX + Wokwi (Level 1–3)

- **Nama:** Fadliatul Amaliyah
- **NIM:** 2410010585
- **Kelas:** 5C Reguler Banjarmasin
- **Mata Kuliah:** Pemrograman Internet of Things (SIF1502)
- **Level yang Dikerjakan:** Level 1 (Dasar), Level 2 (Menengah), & Level 3 (Lanjutan / Bonus)
- **Link Proyek Wokwi Level 1:** [Buka Simulasi Wokwi Level 1][(LINK_WOKWI_LEVEL_1)](https://wokwi.com/projects/482002615888320513)
- **Link Proyek Wokwi Level 2:** [Buka Simulasi Wokwi Level 2][(LINK_WOKWI_LEVEL_2)](https://wokwi.com/projects/482004023046090753)
- **Link Proyek Wokwi Level 3:** [[Buka Simulasi Wokwi Level 3](LINK_WOKWI_LEVEL_3)](https://wokwi.com/projects/482004103962612737)
- **Link Video Demo (Google Drive):** [Tonton Video Demo Level 1–3][(LINK_VIDEO_GOOGLE_DRIVE)](https://drive.google.com/file/d/1F71wv8BiCjrQyAf7LoO1p2O91lQLLvNk/view?usp=share_link)

---

## 1. Deskripsi Singkat Sistem

Sistem ini merupakan simulasi kontrol dan monitoring perangkat Internet of Things (IoT) secara dua arah (*bidirectional*) antara mikrokontroler **ESP32 (Wokwi)** dan **Node-RED Dashboard** menggunakan broker MQTT publik **`broker.emqx.io` (port `1883`)**. Seluruh topik komunikasi menggunakan prefiks NIM `2410010585` agar terisolasi dan mencakup seluruh fitur dari Level 1 hingga Level 3:

1. **Level 1 (Dasar):** Pembacaan suhu dari sensor DHT22 (`GPIO 15`) setiap 3–5 detik ke Gauge Node-RED serta kontrol sakelar LED (`GPIO 2`) ON/OFF dilengkapi umpan balik (*feedback*) status aktual dari ESP32.
2. **Level 2 (Menengah):** Pengaturan tingkat kecerahan LED menggunakan sinyal PWM (`0–255`) melalui *slider* dashboard serta deteksi otomatis alarm suhu tinggi ketika suhu melebihi batas **$35^\circ\text{C}$** dengan indikator peringatan berwarna merah pada dashboard.
3. **Level 3 (Lanjutan / Bonus):** Penambahan aktuator **Buzzer (`GPIO 4`)** dan **Motor Servo Ventilasi (`GPIO 13`, $0\text{--}180^\circ$)** yang mendukung dua mode operasi:
   - **Mode `MANUAL`:** Buzzer dan sudut bukaan servo dikendalikan secara langsung oleh pengguna dari tombol dan *slider* di Node-RED Dashboard.
   - **Mode `AUTO`:** Sistem merespons kondisi suhu secara otomatis—ketika suhu **$> 35^\circ\text{C}$**, buzzer berbunyi dan servo membuka ventilasi ke sudut **$90^\circ$**; ketika suhu kembali normal (**$\le 35^\circ\text{C}$**), buzzer mati dan servo menutup kembali ke **$0^\circ$**.

---

## 2. Arsitektur Komunikasi MQTT

```text
+-----------------------------------+          MQTT (broker.emqx.io:1883)          +-----------------------------------+
|       PERANGKAT IoT (WOKWI)       |  =========================================>  |        NODE-RED DASHBOARD         |
|           ESP32 DevKit            |   Uplink: Suhu, Alarm, Feedback Status       |        (Antarmuka Pengguna)       |
|                                   |                                              |                                   |
| - Sensor DHT22 (GPIO 15)          |  <=========================================  | - Gauge Suhu & Notifikasi Alarm   |
| - LED + Resistor 220Ω (GPIO 2)    |   Downlink: LED, PWM, Mode, Buzzer, Servo    | - Switch LED & Slider PWM (0-255) |
| - Buzzer (GPIO 4)                 |                                              | - Switch Mode (AUTO/MANUAL)       |
| - Motor Servo (GPIO 13)           |                                              | - Switch Buzzer & Slider Servo    |
+-----------------------------------+                                              +-----------------------------------+
