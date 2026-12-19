# Tugas 1 — ROS 2 Jazzy (`controller`)

Dokumentasi pengerjaan modul **ROS 2** untuk **Magang Banyubramanta — Divisi Programming** pada lingkungan **Ubuntu 24.04** dengan **ROS 2 Jazzy Jalisco**.

## Identitas Singkat

- **Nama:** Marvel Roland Manalu
- **NRP:** 5023261037
- **Link Dokumentasi (Screenshot / Video):** https://drive.google.com/drive/folders/10PgacZvwi5cF22vno2vj-OR2JCpzjTnj?usp=drive_link

## Deskripsi Tugas

Sesuai instruksi pada modul, tugas ini meminta pembuatan sebuah *package* ROS 2 bernama **`controller`** yang berisi node untuk membaca input dari **joystick** (menggunakan package `joy`) dan mengirimkan perintah pergerakan **`x`**, **`y`**, **`depth`**, dan **`yaw`** ke topic **`/cmd_vel`**, ditambah fitur pendukung yang relevan untuk sistem ROV/AUV (seperti *roll*, *pitch*, dan *arming*).

## Struktur Package

```text
controller/
├── CMakeLists.txt
├── package.xml
├── include/
│   └── controller/
│       └── controller.hpp
└── src/
    ├── controller.cpp
    └── main.cpp
```

## Penjelasan Komponen

### `controller_node` (`main.cpp`, `controller.hpp`, `controller.cpp`)

Node utama C++ (`rclcpp`) yang bertindak sebagai penerjemah input gamepad menjadi perintah kecepatan ROV:

- **Subscriber:** `/joy` (`sensor_msgs/msg/Joy`, queue size `10`)
- **Publisher:** `/cmd_vel` (`geometry_msgs/msg/Twist`, queue size `10`)
- **Keamanan (Arming):** Menggunakan *toggle* dengan deteksi *rising edge* pada `buttons[0]` (tombol silang/A). Selama status `is_armed_` bernilai `false`, node hanya mempublikasikan pesan `Twist` bernilai nol.
- **Safety Watchdog (Timeout):** Timer `100 ms` memeriksa selisih waktu sejak pesan `/joy` terakhir diterima. Jika lebih dari **`0.5` detik** saat sedang *armed*, node otomatis melakukan *disarm*, mempublikasikan nilai nol ke `/cmd_vel`, dan mengunci status `cross_was_pressed_ = true` untuk mencegah re-arm otomatis apabila tombol masih tertahan.
- **Validasi Input:** Mengabaikan pesan `/joy` apabila jumlah elemen `axes < 8` atau `buttons < 1`.

**Pemetaan Joystick ke `/cmd_vel`:**

| Sumbu / Tombol | Indeks `/joy` | Field `/cmd_vel` (`Twist`) | Fungsi Gerak |
| :--- | :--- | :--- | :--- |
| Left Stick Y | `axes[1]` | `linear.x` | Maju / Mundur (*Surge*) |
| Left Stick X | `axes[0]` | `linear.y` | Kiri / Kanan (*Sway*) |
| D-Pad Vertical | `axes[7]` | `linear.z` | Naik / Turun (*Depth / Heave*) |
| Right Stick X | `axes[3]` | `angular.x` | Miring (*Roll*) |
| Right Stick Y | `axes[4]` | `angular.y` | Angguk (*Pitch*) |
| D-Pad Horizontal | `axes[6]` | `angular.z` | Putar (*Yaw*) |
| Tombol Cross / A | `buttons[0]` | Internal (`is_armed_`) | *Toggle Arm / Disarm* |

## Prasyarat & Instalasi

```bash
sudo apt update
sudo apt install ros-jazzy-joy
```

## Cara Build & Menjalankan

### 1. Build Package

Salin folder `controller` ke dalam `~/ros2_ws/src/`, lalu jalankan:

```bash
cd ~/ros2_ws
source /opt/ros/jazzy/setup.bash
colcon build --packages-select controller
source install/setup.bash
```

### 2. Jalankan Node

Buka 3 terminal terpisah (pastikan sudah melakukan `source /opt/ros/jazzy/setup.bash` dan `source ~/ros2_ws/install/setup.bash`):

```bash
# Terminal 1 — Driver joystick
ros2 run joy joy_node
```

```bash
# Terminal 2 — Node controller
ros2 run controller controller_node
```

```bash
# Terminal 3 — Verifikasi output /cmd_vel
ros2 topic echo /cmd_vel
```

Tekan tombol **`buttons[0]`** (Cross/A) sekali untuk melakukan *arm*, lalu gerakkan analog atau D-pad untuk melihat perubahan nilai pada `/cmd_vel`.

## Troubleshooting

| Kendala | Penyebab | Solusi |
| :--- | :--- | :--- |
| `Package 'controller' not found` atau `No executable found` | Workspace belum di-*build* atau belum di-*source* | Jalankan `colcon build --packages-select controller` lalu `source ~/ros2_ws/install/setup.bash` di setiap terminal baru. |
| `/cmd_vel` selalu bernilai `0.0` saat joystick digerakkan | Status node masih *disarmed* atau indeks tombol/sumbu berbeda | Tekan tombol `buttons[0]` (Cross/A) untuk mengaktifkan *arm*. Cek indeks tombol/sumbu dengan `ros2 topic echo /joy`. |
| Robot tiba-tiba *disarm* sendiri | Watchdog timeout (`> 0.5` detik) karena koneksi `/joy` terputus | Pastikan `joy_node` berjalan dan joystick terhubung stabil. |
