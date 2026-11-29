# CHALLENGE: Sistem Kontrol Jarak Jauh dengan Node-RED + EMQX + Wokwi

Pemrograman Internet of Things (SIF1502) - Pertemuan 10, Kontrol Jarak Jauh (Web/Mobile)
Program Studi Sistem Informasi, Fakultas Teknologi Informasi, UNISKA Banjarmasin
Dosen: Ahmadi, M.Kom

|           |                                           |
| --------- | ----------------------------------------- |
| Nama      | Siti Ekarina Septianor                    |
| NIM       | 2410010364                                |
| Broker    | `broker.emqx.io:1883` (publik, tanpa TLS) |
| Simulator | Wokwi (ESP32)                             |
| Dashboard | Node-RED + node-red-dashboard             |

## Deskripsi

Sistem IoT monitoring dan kontrol jarak jauh dengan komunikasi dua arah melalui MQTT.
ESP32 yang disimulasikan di Wokwi membaca suhu dari sensor DHT22 lalu mengirimnya ke
broker EMQX (uplink). Dashboard Node-RED menampilkan data tersebut, dan dari dashboard
pengguna dapat mengirim perintah ke ESP32 (downlink). ESP32 membalas dengan status
terkini (feedback) agar dashboard selalu sesuai dengan kondisi perangkat yang sebenarnya.

## Arsitektur Sistem (Diagram Blok)

```
+-------------------------+        +--------------------+        +---------------------------+
|  ESP32 (Wokwi)          |        |  Broker MQTT       |        |  Node-RED Dashboard       |
|                         |        |  broker.emqx.io    |        |  localhost:1880/ui        |
|  DHT22   -> GPIO 15     | publish|                    |subscribe|                          |
|  LED     -> GPIO 2      |------->| iot/2410010364/... |-------->| gauge suhu, teks status   |
|  Buzzer  -> GPIO 4  (L3)|        |                    |         |                           |
|  Servo   -> GPIO 13 (L3)|<-------|                    |<--------| switch, slider (kontrol)  |
|                         |subscribe|                   | publish |                           |
+-------------------------+        +--------------------+        +---------------------------+
```

- **Uplink (monitoring):** ESP32 membaca DHT22, publish ke `sensor/suhu`, Node-RED `mqtt in` lalu `ui_gauge`.
- **Downlink (kontrol):** `ui_switch` dan `ui_slider` lalu `mqtt out`, ESP32 menerima di fungsi callback dan mengubah GPIO.
- **Feedback:** ESP32 mempublikasikan status setelah menjalankan perintah, Node-RED menampilkannya di `ui_text`.

## Struktur Repo

```
.
├── README.md
├── video-demo-level3.7z
├── level1/
│   ├── sketch.ino
│   ├── diagram.json
│   ├── libraries.txt
│   ├── flow-level1.json
│   └── screenshot wokwi dan dashboard
├── level2/
│   ├── sketch.ino
│   ├── diagram.json
│   ├── libraries.txt
│   ├── flow-level2.json
│   └── screenshot wokwi dan dashboard
└── level3/
    ├── sketch.ino
    ├── diagram.json
    ├── libraries.txt
    ├── flow-level3.json
    └── screenshot wokwi dan dashboard
```

## Link Project Wokwi

| Level   | Link                                          |
| ------- | --------------------------------------------- |
| Level 1 | https://wokwi.com/projects/481986230566239233 |
| Level 2 | https://wokwi.com/projects/481987462330689537 |
| Level 3 | https://wokwi.com/projects/481996455794936833 |

## Link Video Demo

| Level   | Link                                          |
| ------- | --------------------------------------------- |
| Level 1 | https://drive.google.com/file/d/1ogTOFz4_d2KCG1QMIsIt8pWxarH6tV6X/view?usp=sharing |
| Level 2 | https://drive.google.com/file/d/1Ez6jwSBxI6_QuoEJ5r-SREgFi86BNRJ9/view?usp=sharing |
| Level 3 | https://drive.google.com/file/d/1iyCwNWq0H1O9JfJmK8kBg9zCo2ETo5Dt/view?usp=sharing |

## Daftar Topik MQTT

Semua topik memakai prefiks `iot/2410010364/` untuk menghindari konflik di broker publik.

| Fungsi        | Topik                            | Arah              | Payload              | Level |
| ------------- | -------------------------------- | ----------------- | -------------------- | ----- |
| Suhu          | `iot/2410010364/sensor/suhu`     | ESP32 ke Node-RED | Angka, contoh `27.5` | 1     |
| Kontrol LED   | `iot/2410010364/aktuator/led`    | Node-RED ke ESP32 | `ON` / `OFF`         | 1     |
| Status LED    | `iot/2410010364/status/led`      | ESP32 ke Node-RED | `ON` / `OFF`         | 1     |
| PWM           | `iot/2410010364/aktuator/pwm`    | Node-RED ke ESP32 | `0` - `255`          | 2     |
| Alarm suhu    | `iot/2410010364/alarm/suhu`      | ESP32 ke Node-RED | `ALARM` / `NORMAL`   | 2     |
| Mode          | `iot/2410010364/mode`            | Node-RED ke ESP32 | `AUTO` / `MANUAL`    | 3     |
| Buzzer        | `iot/2410010364/aktuator/buzzer` | Node-RED ke ESP32 | `ON` / `OFF`         | 3     |
| Servo         | `iot/2410010364/aktuator/servo`  | Node-RED ke ESP32 | `0` - `180`          | 3     |
| Status mode   | `iot/2410010364/status/mode`     | ESP32 ke Node-RED | `AUTO` / `MANUAL`    | 3     |
| Status buzzer | `iot/2410010364/status/buzzer`   | ESP32 ke Node-RED | `ON` / `OFF`         | 3     |
| Status servo  | `iot/2410010364/status/servo`    | ESP32 ke Node-RED | `0` - `180`          | 3     |

Topik status mode, buzzer, dan servo adalah tambahan agar dashboard Level 3 dapat
menampilkan status semua aktuator.

## Rangkaian (Pin ESP32)

| Komponen                       | Pin ESP32                        | Level |
| ------------------------------ | -------------------------------- | ----- |
| DHT22 (SDA)                    | GPIO 15 (VCC ke 3V3, GND ke GND) | 1     |
| LED (melalui resistor 220 ohm) | GPIO 2                           | 1     |
| Buzzer                         | GPIO 4                           | 3     |
| Servo (PWM)                    | GPIO 13 (V+ ke 5V, GND ke GND)   | 3     |

## Library Arduino (Wokwi)

- `PubSubClient`
- `DHT sensor library`
- `ESP32Servo` (Level 3)

## Penjelasan Level

### Level 1 - Dasar

1. ESP32 membaca DHT22 dan publish suhu tiap **5 detik**.
2. Node-RED menampilkan suhu pada `ui_gauge` (rentang 0 - 50 °C).
3. `ui_switch` mengirim `ON`/`OFF` ke topik kontrol LED.
4. ESP32 menyalakan atau mematikan LED pada **GPIO 2**.
5. ESP32 publish status LED, Node-RED menampilkannya pada `ui_text`.

### Level 2 - Menengah (tambahan dari Level 1)

1. `ui_slider` (0 - 255) mengirim nilai PWM ke ESP32.
2. ESP32 mengatur kecerahan LED dengan `ledcWrite()`. Nilai PWM lebih dari 0 menyalakan LED, nilai 0 mematikannya.
3. Node-RED menampilkan notifikasi berwarna **merah** jika suhu lebih dari 35 °C, dan hijau jika normal.
4. ESP32 publish `ALARM` ke topik alarm saat suhu lebih dari 35 °C, dan `NORMAL` saat kembali normal.

### Level 3 - Lanjutan / Bonus (tambahan dari Level 2)

1. Tambahan aktuator: buzzer (GPIO 4) dan servo (GPIO 13).
2. Node-RED memiliki `ui_switch` mode (ON = AUTO, OFF = MANUAL), `ui_switch` buzzer, dan `ui_slider` servo (0 - 180).
3. **Mode AUTO:** suhu lebih dari 35 °C membuat buzzer menyala dan servo ke 90°. Suhu 35 °C atau kurang membuat buzzer mati dan servo kembali ke 0°. Perintah manual ditolak saat mode AUTO.
4. **Mode MANUAL:** buzzer dan servo dikontrol penuh dari dashboard. Saat berpindah dari AUTO ke MANUAL, ESP32 mengembalikan aktuator ke kondisi aman (buzzer OFF, servo 0°).
5. Dashboard menampilkan status mode dan status semua aktuator. Switch (LED, mode, buzzer) dan slider servo ikut bergerak mengikuti status yang dikirim ESP32, sehingga tampilan dashboard selalu sama dengan kondisi perangkat.

**Cara memakai mode di dashboard Level 3**

- Switch **Mode** posisi ON berarti **AUTO**, posisi OFF berarti **MANUAL**. ESP32 selalu mulai dari MANUAL.
- Reaksi AUTO terjadi saat data suhu baru dikirim (paling lama 5 detik setelah suhu diubah).
- Pada mode AUTO, switch buzzer dan slider servo diabaikan oleh ESP32 (Serial Monitor menampilkan `Ditolak: mode AUTO`).
- Kondisi sebenarnya perangkat dapat dilihat pada teks **Status Mode**, **Status Buzzer**, dan **Servo** di grup Status Perangkat.

## Cara Menjalankan

### 1. Wokwi (ESP32)

1. Buka https://wokwi.com, buat project baru **ESP32** (Arduino).
2. Salin isi `sketch.ino`, `diagram.json`, dan `libraries.txt` dari folder level yang dipilih.
3. Klik **Start simulation**. Serial Monitor menampilkan koneksi WiFi, koneksi MQTT, dan publish suhu.

> Jalankan satu simulasi Wokwi saja pada satu waktu karena semua level memakai topik yang sama.

### 2. Node-RED

1. Jalankan Node-RED (`node-red`) lalu buka `http://localhost:1880`.
2. Pasang palet `node-red-dashboard` jika belum ada (Menu, Manage palette).
3. Menu, **Import**, pilih `flow-levelX.json`, pilih _Import to: new flow_, lalu **Deploy**.
4. Pastikan semua node mqtt berstatus hijau **connected**.
5. Buka dashboard di `http://localhost:1880/ui` dan pilih tab **Challenge Level X**.

### 3. Verifikasi dengan MQTT Explorer (opsional)

Hubungkan ke `broker.emqx.io` port 1883, lalu subscribe `iot/2410010364/#` untuk melihat
semua pesan yang lewat.

## Hasil Pengujian

### Level 1

| Pengujian                                              | Hasil    |
| ------------------------------------------------------ | -------- |
| Suhu DHT22 tampil di gauge dan diperbarui tiap 5 detik | Berhasil |
| Switch ON: LED Wokwi menyala                           | Berhasil |
| Switch OFF: LED Wokwi padam                            | Berhasil |
| Status LED di dashboard sesuai kondisi LED             | Berhasil |

Screenshot Serial Monitor Wokwi: `level1/serial-monitor.png`
Screenshot Dashboard: `level1/dashboard.png`
Video demo: `level1/video-demo.mp4`

### Level 2

| Pengujian                                          | Hasil    |
| -------------------------------------------------- | -------- |
| Slider PWM mengubah kecerahan LED                  | Berhasil |
| Suhu di atas 35 °C: notifikasi merah muncul        | Berhasil |
| ESP32 publish `ALARM` ke topik alarm               | Berhasil |
| Suhu kembali normal: notifikasi hijau dan `NORMAL` | Berhasil |

Screenshot Serial Monitor Wokwi: `level2/serial-monitor.png`
Screenshot Dashboard: `level2/dashboard.png`
Video demo: `level2/video-demo.mp4`

### Level 3

| Pengujian                                                  | Hasil    |
| ---------------------------------------------------------- | -------- |
| Mode MANUAL: buzzer dan servo dikontrol dari dashboard     | Berhasil |
| Mode AUTO, suhu di atas 35 °C: buzzer ON dan servo 90°     | Berhasil |
| Mode AUTO, suhu 35 °C atau kurang: buzzer OFF dan servo 0° | Berhasil |
| Status mode dan semua aktuator tampil di dashboard         | Berhasil |

Screenshot Serial Monitor Wokwi: `level3/serial-monitor.png`
Screenshot Dashboard: `level3/dashboard.png`
Video demo: `level3/video-demo.mp4`

## Kendala dan Solusi

Isi bagian ini sesuai pengalaman pengerjaanmu.

| Level | Kendala                                                                                  | Solusi                                                                                                                |
| ----- | ---------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------- |
| 1     | ESP32 membutuhkan waktu untuk terhubung ke WiFi dan broker MQTT.                         | Memeriksa konfigurasi WiFi, alamat broker, port, dan koneksi internet hingga perangkat berhasil terhubung.            |
| 2     | Pengaturan PWM LED perlu disesuaikan dengan versi Arduino ESP32 Core yang digunakan.     | Menggunakan kondisi ESP_ARDUINO_VERSION_MAJOR agar fungsi PWM kompatibel dengan ESP32 Core versi 2.x dan 3.x.         |
| 3     | Pengaturan beberapa aktuator dan mode AUTO/MANUAL membutuhkan pengendalian yang berbeda. | Memisahkan logika kontrol berdasarkan mode agar buzzer dan servo bekerja sesuai perintah dashboard atau kondisi suhu. |

## Catatan

- Broker EMQX bersifat publik, jadi topik wajib memakai prefiks NIM agar tidak bercampur dengan pengguna lain.
- ESP32 memakai ID klien acak pada setiap koneksi agar tidak saling memutus dengan klien lain di broker publik.
- Node-RED membutuhkan koneksi internet ke `broker.emqx.io` port 1883.
