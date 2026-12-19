# Tugas 3 — ArduSub, QGroundControl, dan MAVROS (`rov_bridge`)

Dokumentasi pengerjaan modul **ArduSub, QGroundControl, dan MAVROS** untuk **Magang Banyubramanta — Divisi Programming** pada lingkungan **Ubuntu 24.04** dengan **ROS 2 Jazzy Jalisco**.

## Identitas Singkat

- **Nama:** Marvel Roland Manalu
- **NRP:** 5023261037
- **Link Dokumentasi (Screenshot / Video):** https://drive.google.com/drive/folders/1f1s-dosBEbthkyddI8bhrZylXGc4dml9?usp=drive_link

## Inti Materi & Prasyarat Penting

- **ArduSub:** Firmware *open-source* bagian dari ArduPilot yang berjalan di memori internal Pixhawk untuk membaca sensor (IMU, kompas, *depth sensor*), EKF, stabilisasi, *motor mixing*, dan *failsafe*. Perilakunya diatur lewat parameter di QGC.
- **QGroundControl (QGC):** *Ground Control Station* (GCS) untuk setup awal (firmware, frame, kalibrasi sensor, motor, failsafe) dan pemantauan telemetri.
- **MAVROS:** Node ROS 2 yang menjadi jembatan protokol **MAVLink ↔ topic/service ROS 2** agar node lain cukup berinteraksi melalui topic/service standar.
- **Prasyarat wajib:** Dataset **GeographicLib** wajib terpasang sebelum menjalankan `mavros_node`. Jika memakai Pixhawk fisik via USB, pastikan user sudah masuk grup `dialout` dan `ModemManager.service` dinonaktifkan agar tidak merebut port serial.

## Struktur Package

```text
rov_bridge/
├── CMakeLists.txt
├── package.xml
└── src/
    └── mavlink_bridge_node.cpp
```

## Penjelasan Implementasi `mavlink_bridge_node`

Package **`rov_bridge`** berisi satu node C++ (`rclcpp`) yang menjembatani input joystick ke perintah *RC override* ArduSub:

- **Subscriber:** `/joy` (`sensor_msgs/msg/Joy`, queue size `10`)
- **Publisher:** `/mavros/rc/override` (`mavros_msgs/msg/OverrideRCIn`, queue size `10`)
- **Validasi Input:** Mengabaikan pesan `/joy` apabila jumlah elemen `axes < 5`.
- **Fitur Keselamatan yang Ditambahkan:**
  1. **Deadzone (`0.05`):** Input analog dengan `|v| < 0.05` otomatis dikembalikan ke nilai netral **`1500` µs** agar *thruster* tidak berputar akibat *stick drift*.
  2. **Pembatas PWM (`1300–1700` µs):** Nilai input dibatasi pada rentang `[-1.0, 1.0]` lalu diskalakan dengan `1500 + 200 * v` (lebih aman dibanding rentang penuh `1100–1900` µs saat pengujian awal).

**Pemetaan Joystick ke Channel `OverrideRCIn`:**

| Channel ArduSub | Indeks `msg.channels` | Input `/joy` | Fungsi Gerak | Nilai |
| :--- | :--- | :--- | :--- | :--- |
| Channel 1 | `channels[0]` | — | Pitch | `1500` (netral) |
| Channel 2 | `channels[1]` | — | Roll | `1500` (netral) |
| Channel 3 | `channels[2]` | `axes[4]` | Throttle (naik/turun) | `1300–1700` µs |
| Channel 4 | `channels[3]` | `axes[3]` | Yaw | `1300–1700` µs |
| Channel 5 | `channels[4]` | `axes[1]` | Forward (maju/mundur) | `1300–1700` µs |
| Channel 6 | `channels[5]` | `axes[0]` | Lateral (geser kiri/kanan) | `1300–1700` µs |
| Channel 7–18 | `channels[6..17]` | — | Tidak di-override | `0` |

## Prasyarat & Instalasi

```bash
sudo apt update
sudo apt install ros-jazzy-mavros ros-jazzy-mavros-extras -y
sudo ros2 run mavros install_geographiclib_datasets.sh
```

*(Opsional untuk koneksi hardware USB)*:

```bash
sudo usermod -aG dialout "$(id -un)"
sudo systemctl mask --now ModemManager.service
```

## Cara Build & Menjalankan

### 1. Build Package `rov_bridge`

> **Catatan di repo `~/TugasMagang`:** Folder `Tugas3_ArduSub/` diberi file **`COLCON_IGNORE`** agar nama package `rov_bridge` tidak bentrok dengan `Tugas5_Gazebo/rov_bridge`. Jika ingin mem-build versi Tugas 3 saja, salin folder `rov_bridge` ke `~/ros2_ws/src/` atau build menggunakan `--base-paths Tugas3_ArduSub`.

```bash
cd ~/ros2_ws
source /opt/ros/jazzy/setup.bash
colcon build --packages-select rov_bridge
source install/setup.bash
```

### 2. Menjalankan ArduSub SITL & MAVROS

```bash
# Terminal 1 — ArduSub SITL
cd ~/ardupilot/ArduSub
sim_vehicle.py -v ArduSub --console
```

```bash
# Terminal 2 — MAVROS
ros2 launch mavros apm.launch fcu_url:=udp://:14551@
```

```bash
# Terminal 3 — Verifikasi koneksi
ros2 topic echo /mavros/state
```

### 3. Arming, Ganti Mode & RC Override

```bash
# Ganti mode ke MANUAL
ros2 service call /mavros/set_mode mavros_msgs/srv/SetMode "{base_mode: 0, custom_mode: 'MANUAL'}"

# Arm
ros2 service call /mavros/cmd/arming mavros_msgs/srv/CommandBool "{value: true}"

# Kirim perintah maju pelan (CH5 = 1550) secara kontinu 10 Hz
ros2 topic pub -r 10 /mavros/rc/override mavros_msgs/msg/OverrideRCIn \
  "{channels: [1500, 1500, 1500, 1500, 1550, 1500, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]}"

# Pantau keluaran PWM ke ESC
ros2 topic echo /mavros/rc/out

# Disarm setelah selesai
ros2 service call /mavros/cmd/arming mavros_msgs/srv/CommandBool "{value: false}"
```

### 4. Menjalankan `rov_bridge` (`mavlink_bridge_node`)

```bash
# Terminal 1 — Driver joystick (atau publish /joy manual jika tanpa joystick)
ros2 run joy joy_node

# Terminal 2 — Node MAVLink Bridge
ros2 run rov_bridge mavlink_bridge_node

# Terminal 3 — Pantau hasil PWM di /mavros/rc/out
ros2 topic echo /mavros/rc/out
```

---
## Jawaban Pertanyaan

1. **Kenapa QGC dan MAVROS tidak boleh sama-sama membuka port serial yang sama?**
   Karena satu port USB/serial hanya dapat diakses oleh **satu program pada satu waktu**. Jika QGC dan MAVROS sama-sama mencoba membukanya, salah satu program akan gagal atau mengalami *error*. Saat operasi normal, **MAVROS** memegang port serial ke Pixhawk lalu meneruskan pesan MAVLink ke QGC melalui jaringan UDP (`gcs_url`).

2. **Kenapa mode `ALT_HOLD` bisa dipilih kalau sensor kedalaman terpasang, tapi `GUIDED` belum tentu?**
   Mode `ALT_HOLD` (*Depth Hold*) hanya membutuhkan data orientasi (stabilisasi) dan **sensor kedalaman (*pressure*)**. Sementara itu, mode `GUIDED` (serta `POSHOLD` dan `AUTO`) membutuhkan **sumber data posisi bawah air** tambahan seperti DVL atau USBL agar robot dapat mengetahui dan mempertahankan/menuju koordinat posisi tertentu.

3. **Kenapa perintah RC override harus dikirim terus-menerus?**
   Karena pada ArduSub, *RC override* berfungsi seperti sinyal *remote control* virtual yang harus selalu "segar" (dikirim berkala, misalnya `-r 10` atau 10 Hz). Jika pengiriman berhenti dan melewati batas waktu (*timeout*), ArduSub menganggap perintah dari operator/mini PC sudah terputus sehingga nilai override tidak lagi dipertahankan.

4. **Apa yang tidak bisa kalian pelajari dari SITL atau Fake Pixhawk dibandingkan hardware asli?**
   - **Tidak bisa mempraktikkan** *flashing* firmware ke board fisik, kalibrasi sensor nyata, maupun pengujian arah putar motor/thruster sungguhan.
   - **Tidak memunculkan kendala khas hardware**, seperti masalah *clone* Pixhawk, kabel USB/serial, ESC, maupun konfigurasi *power*.
   - **Fisika & sensor disederhanakan:** Nilai sensor dan perilaku fisika air di SITL tidak merepresentasikan kondisi asli di dalam air (sedangkan *Fake Pixhawk* bahkan tidak menjalankan ArduSub, *motor mixing*, stabilisasi, maupun *failsafe*, serta tidak tersambung ke QGC).

## Troubleshooting

| Kendala | Penyebab | Solusi |
| :--- | :--- | :--- |
| `Permission denied` pada `/dev/ttyACM0` | User belum masuk grup `dialout` | Jalankan `sudo usermod -aG dialout $USER`, lalu *logout* dan *login* kembali. |
| `mavros_node` langsung mati saat start | Dataset GeographicLib belum terpasang | Jalankan `sudo ros2 run mavros install_geographiclib_datasets.sh`. |
| `connected: false` pada `/mavros/state` | Port/baudrate salah atau port sedang dipakai QGC | Cek argumen `fcu_url` dan tutup program lain yang memegang port yang sama. |
| Topic ada tetapi `ros2 topic echo` kosong | QoS tidak cocok | Tambahkan opsi `--qos-reliability best_effort`. |
| Data topic jarang / tidak muncul | *Stream rate* dari Pixhawk rendah | Panggil service `/mavros/set_stream_rate` dengan `message_rate: 10`. |
| Thruster diam padahal sudah *armed* | Override tidak dikirim kontinu atau mode belum sesuai | Kirim dengan `-r 10`, pastikan mode sudah sesuai (`MANUAL`), dan cek `/mavros/rc/out`. |