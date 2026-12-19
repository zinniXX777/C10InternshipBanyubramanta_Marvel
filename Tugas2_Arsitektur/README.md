# Tugas 2 — Arsitektur ROV/AUV (Diagram Aliran Data ROS 2)

Dokumentasi pengerjaan modul **Arsitektur ROV/AUV** untuk **Magang Banyubramanta — Divisi Programming**.

## Identitas Singkat

- **Nama:** Marvel Roland Manalu
- **NRP:** 5023261037

## Deskripsi Tugas

Membuat diagram aliran data ROS 2 lengkap dari sensor hingga aktuator dengan ketentuan:

1. Menggunakan notasi *package*, *node*, dan label tipe *message* sesuai modul.
2. Menghilangkan package **GUI**.
3. Menambahkan jalur perangkat keras dari **MAVROS Node → Pixhawk (ArduSub) → ESC → Thruster**.
4. Membedakan warna **jalur data naik** (sensor/telemetri ke Mini PC) dan **jalur data turun** (perintah gerak ke aktuator).
5. Menjawab pertanyaan analisis apabila kamera mati serta pertanyaan *checkpoint* pada modul.

## Diagram Aliran Data

![Diagram Arsitektur ROV/AUV](flowchart_Arsitektur.png)

> **Catatan Legenda Warna:**
> - **Biru** → **Jalur Data Naik** (`Camera` → `Vision Node` → `QR Scan Node` / `Object Detection Node`; serta `Depth Sensor` → `Pixhawk` → `MAVROS Node` → `Telemetry Node` & `Depth Node`)
> - **Merah** → **Jalur Data Turun** (`Joystick` → `Joy Node` → `MAVLink Bridge Node` → `MAVROS Node` → `Pixhawk` → `ESC` → `Thruster`)

## Ringkasan Komponen & Aliran Data

| Package / Layer | Node / Hardware | Fungsi Utama |
| :--- | :--- | :--- |
| **Teleop** | `Joy Node`, `MAVLink Bridge Node` | Membaca input joystick (`sensor_msgs/Joy`) dan menerjemahkannya ke perintah gerak (`mavros_msgs/OverrideRCIn`). |
| **Vision** | `Vision Node`, `QR Scan Node`, `Object Detection Node` | Mengambil *frame* kamera (`sensor_msgs/Image`) untuk deteksi QR dan objek. |
| **Navigation** | `Depth Node` | Mengolah data kedalaman robot. |
| **Base** | `MAVROS Node`, `Telemetry Node` | Menerjemahkan protokol **MAVLink ↔ topic/service ROS 2** dan menggabungkan status ke `custom_msgs/ROVState`. |
| **Flight Controller** | Pixhawk (ArduSub) | Membaca IMU/kompas/depth sensor, EKF, stabilisasi, *motor mixing*, *failsafe*, dan mengeluarkan sinyal PWM (1100–1900 µs). |
| **Actuator** | ESC & Thruster | ESC mengubah sinyal PWM dari Pixhawk menjadi daya motor thruster. |

## Jawaban Tugas: Jika Kamera Mati

Apabila kamera mati, seluruh proses yang bergantung pada *pipeline* **Vision** (`Vision Node`, `QR Scan Node`, dan `Object Detection Node`) tidak akan menerima data gambar sehingga fitur deteksi objek dan pembacaan QR berbasis visual berhenti berfungsi. Namun, **sistem inti robot tetap dapat beroperasi dengan normal**: **Pixhawk (ArduSub)** tetap membaca sensor internal (IMU, kompas, dan *depth sensor*), menjalankan EKF, stabilisasi, *failsafe*, serta mengeluarkan sinyal PWM ke **ESC dan thruster**. Di sisi Mini PC, **MAVROS Node**, **Telemetry Node**, **Depth Node**, dan kendali manual **teleop** (`Joy Node` → `MAVLink Bridge Node` → `MAVROS`) tetap berjalan sehingga operator tetap bisa mengendalikan robot dan memantau status/kedalaman secara aman.

## Jawaban Pertanyaan Checkpoint

1. **Kenapa *depth sensor* dihubungkan ke Pixhawk, sedangkan kamera ke Mini PC?**
   Karena *depth sensor* (bersama IMU dan kompas) digunakan langsung oleh Pixhawk untuk stabilisasi *real-time* (seperti mode *DEPTH_HOLD*), sehingga harus dibaca cepat, konsisten, dan langsung tanpa bergantung pada Mini PC. Sebaliknya, kamera menghasilkan data berukuran besar yang membutuhkan komputasi berat (seperti deteksi objek dan pemindaian QR), sehingga cocok diproses langsung oleh Mini PC.

2. **Apa yang terjadi kalau MAVROS Node mati? Bagian mana yang masih jalan, bagian mana yang berhenti?**
   Jembatan komunikasi antara ROS 2 dan Pixhawk terputus. Semua *pipeline* yang melewati MAVROS akan berhenti: perintah gerak dari Mini PC/teleop tidak sampai ke Pixhawk (jalur data turun berhenti), dan data status/IMU/baterai dari Pixhawk tidak lagi masuk ke `Telemetry Node` maupun node ROS 2 lainnya (jalur data naik dari FC berhenti). Namun, node lokal Mini PC yang tidak bergantung pada FC (`Vision Node`, `QR Scan Node`, `Object Detection Node`, dan `Joy Node`) tetap berjalan. Di sisi perangkat keras, **Pixhawk tetap hidup** untuk menjaga stabilisasi dan menjalankan **failsafe** ketika koneksi MAVLink hilang.

3. **Kenapa perintah ke thruster tidak dikirim langsung dari Mini PC ke ESC?**
   Karena Mini PC bertugas menangani komputasi berat (ROS 2, *computer vision*, *behavior tree*) yang tidak menjamin ketepatan waktu *real-time* dan bisa mengalami *hang*. Pengendalian thruster (*motor mixing*, pembacaan sensor stabilisasi, PWM ke ESC, dan *failsafe*) harus ditangani oleh **Flight Controller (Pixhawk)** agar respons cepat, konsisten, dan robot tetap aman meskipun Mini PC bermasalah.

4. **Kalau joystick dan Behaviour Tree mengirim perintah bersamaan, apa masalahnya?**
   Terjadi konflik perintah (*race condition*/tumpang tindih) pada `MAVLink Bridge` dan MAVROS menuju Pixhawk sehingga gerakan robot menjadi tidak stabil dan tidak terprediksi. Karena itu harus ada aturan prioritas bahwa **hanya satu sumber kendali yang aktif pada satu waktu**, dan operator manusia selalu bisa mengambil alih (*override*) menggunakan joystick.

## Troubleshooting

| Kendala | Penyebab | Solusi |
| :--- | :--- | :--- |
| Diagram membingungkan antara jalur naik & turun | Semua panah memakai warna yang sama | Pisahkan warna secara konsisten antara panah data sensor/telemetri (naik) dan panah perintah kontrol (turun), lalu tambahkan legenda. |
| Gambar tidak tampil di GitHub `README.md` | Nama file atau *path* di Markdown tidak sesuai (huruf besar/kecil sensitif) | Pastikan path `![...](flowchart_Arsitektur.png)` persis sama dengan nama file `.png` di folder `Tugas2_Arsitektur/`. |