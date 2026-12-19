# Final Project Individu — Simulasi Mini-ROV (Membanyu)

Integrasi seluruh modul magang **Divisi Programming Banyubramanta ITS** ke dalam satu *pipeline* simulasi **Mini-ROV (`membanyu`)** beserta manipulator menggunakan **Gazebo Harmonic**, **ArduSub SITL**, **MAVROS**, dan **ROS 2 Jazzy**, lengkap dengan kontrol joystick (`ch1`–`ch6`), *arm/disarm*, *suction/servo*, kendali 3 sendi lengan (`manipulator_teleop`), tampilan kamera, dan pemindaian QR code berbasis **OpenCV**.

## 1. Identitas Diri

- **Nama:** Marvel Roland Manalu
- **NRP:** 5023261037
- **Jurusan / Fakultas:** Teknik Biomedik — FTEIC, ITS Surabaya
- **Link Dokumentasi (Link sama dengan Tugas5):** https://drive.google.com/drive/folders/1FpRD3i5eiycp19_ZOqj-TkfBHD2lMO0j?usp=drive_link

## 2. Kesesuaian Komponen Guideline

- **Komponen Wajib:**
  - Repository GitHub rapi dan terstruktur (`~/TugasMagang`).
  - Arsitektur Sistem & ROS 2 (terdokumentasi di `Tugas2_Arsitektur/` dan diagram di bawah).
  - Kontrol Joystick (`joy_node`, `mavlink_bridge_node`, dan `joy_to_manipulator`).
  - Flight Controller Virtual beserta komunikasinya (**ArduSub SITL** + **MAVROS**).
  - Simulasi Gazebo dengan 3D assets (model **`membanyu`** beserta manipulator dan arena/objek simulasi).
- **Komponen Opsional (Nilai Tambahan):**
  - *Computer Vision* dengan **OpenCV** untuk pemindaian QR code (`Script/qr_scanner.py`).
  - *Behavior Tree* pada modul [`Tugas4_BehaviourTree/`](../Tugas4_BehaviourTree/README.md).

## 3. Gambaran Arsitektur

```text
Joystick → joy_node ─┬→ mavlink_bridge_node → MAVROS → ArduSub SITL → Gazebo (Membanyu)
                     │        ├→ /mavros/rc/override (ch1–ch6)
                     │        ├→ /mavros/cmd/arming (ARM/DISARM)
                     │        └→ /model/membanyu/servo_cmd, suction_attach, suction_detach
                     │
                     └→ joy_to_manipulator (manipulator_teleop) → Gazebo (Membanyu)
                              ├→ /model/membanyu/arm_joint_1_cmd (Bahu)
                              ├→ /model/membanyu/arm_joint_2_cmd (Siku)
                              └→ /model/membanyu/servo_cmd (Pergelangan / Gripper)

Kamera Gazebo → /front_camera/image_raw/compressed → rqt_image_view / qr_scanner.py
```

## 4. Penjelasan Tiap Package (`Tugas5_Gazebo/`)

| Package | Peran & Isi Utama |
| :--- | :--- |
| **`banyu_description`** | Berisi deskripsi 3D robot `membanyu` (`urdf/`, `meshes/`), konfigurasi world/arena (`worlds/`), dan `launch/sim.launch.py` untuk menyalakan Gazebo serta menjembatani topik kamera, thruster, `arm_joint_1_cmd`, `arm_joint_2_cmd`, dan `servo_cmd`. |
| **`rov_bridge`** | Berisi `mavlink_bridge_node.cpp` (menerjemahkan input `/joy` menjadi `/mavros/rc/override` `ch1`–`ch6`, *ARM/DISARM*, serta perintah *GRAB/RELEASE* suction/servo) dan `Script/qr_scanner.py` (pemindaian QR code berbasis OpenCV dari kamera simulasi). |
| **`manipulator_teleop`** | Berisi `joy_to_manipulator.py` untuk mengendalikan 3 sendi lengan robot (`arm_joint_1`, `arm_joint_2`, dan `servo_joint`) menggunakan tombol `Btn 4–9` agar tidak bentrok dengan `Btn 0–3` milik `mavlink_bridge_node`. |

## 5. Dependensi & Prasyarat

- Ubuntu 24.04 + **ROS 2 Jazzy** (`/opt/ros/jazzy/setup.bash`)
- **Gazebo Harmonic** + plugin **`ardupilot_gazebo`**
- **ArduSub SITL** (`~/ardupilot/ArduSub`)
- **MAVROS** (`ros-jazzy-mavros`, `ros-jazzy-mavros-extras`) + dataset GeographicLib
- **`joy`** (`ros-jazzy-joy`) & **`ros_gz_bridge`**
- **Python 3** dengan `cv2` (OpenCV) dan `numpy` untuk QR scanner

---

## 6. Langkah Instalasi & Build

### A. Instalasi Dependensi ROS 2 (jika belum terpasang)
```bash
sudo apt update
sudo apt install -y \
  ros-jazzy-joy \
  ros-jazzy-mavros \
  ros-jazzy-mavros-extras
sudo ros2 run mavros install_geographiclib_datasets.sh
```

### B. Build Workspace (`~/TugasMagang`)
Karena di dalam repo terdapat dua package bernama `rov_bridge` (`Tugas3_ArduSub/rov_bridge` dan `Tugas5_Gazebo/rov_bridge`), gunakan `COLCON_IGNORE` pada `Tugas3_ArduSub/` dan `--base-paths Tugas5_Gazebo`:

```bash
cd ~/TugasMagang
touch Tugas3_ArduSub/COLCON_IGNORE   # cukup sekali
source /opt/ros/jazzy/setup.bash
colcon build --base-paths Tugas5_Gazebo
source install/setup.bash
```

---

## 7. How to Run (Urutan Wajib)

### 0. Bersihkan sisa proses lama
```bash
pkill -f "gz sim"
pkill -f ardusub
pkill -f mavproxy
pkill -f mavros
pkill -f joy_node
pkill -f mavlink_bridge_node
pkill -f joy_to_manipulator
pkill -f qr_scanner.py
pkill -f rqt_image_view
```

### 1. Terminal 1 — Gazebo Harmonic
```bash
export GZ_SIM_SYSTEM_PLUGIN_PATH=$HOME/ardupilot_gazebo/build:${GZ_SIM_SYSTEM_PLUGIN_PATH}
source /opt/ros/jazzy/setup.bash
source ~/TugasMagang/install/setup.bash
ros2 launch banyu_description sim.launch.py
```
> Pastikan simulasi di Gazebo berjalan (ikon kiri bawah menampilkan **`||` Pause**, bukan `▶` Play).

### 2. Terminal 2 — ArduSub SITL
```bash
cd ~/ardupilot/ArduSub
sim_vehicle.py -v ArduSub -f vectored --model JSON -L RATBeach
```
Tunggu hingga prompt `MAV>` muncul dan stabil, lalu jalankan perintah ini di konsol MAVProxy:
```text
output add 127.0.0.1:14551
mode manual
```

### 3. Terminal 3 — MAVROS
```bash
source /opt/ros/jazzy/setup.bash
ros2 launch mavros apm.launch fcu_url:=udp://127.0.0.1:14551@
```
Cek koneksi (di terminal baru):
```bash
ros2 topic echo /mavros/state --once
```
Pastikan `connected: true` dan `mode: MANUAL`.

### 4. Terminal 4 — Joystick (`joy_node`)
```bash
source /opt/ros/jazzy/setup.bash
ros2 run joy joy_node --ros-args -p autorepeat_rate:=20.0
```
Pastikan muncul `Opened joystick: ...` di terminal.

### 5. Terminal 5 — `mavlink_bridge_node` (ROV + ARM/DISARM + GRAB/RELEASE)
```bash
source /opt/ros/jazzy/setup.bash
source ~/TugasMagang/install/setup.bash
ros2 run rov_bridge mavlink_bridge_node
```

### 6. Terminal 6 — `joy_to_manipulator` (3 Sendi Lengan)
```bash
source /opt/ros/jazzy/setup.bash
source ~/TugasMagang/install/setup.bash
ros2 run manipulator_teleop joy_to_manipulator
```
*(Opsional: ubah kecepatan gerak sendi dengan `--ros-args -p step:=0.06`.)*

### 7. (Opsional) Kamera & QR Scanner
**Melihat feed kamera:**
```bash
source /opt/ros/jazzy/setup.bash
ros2 run rqt_image_view rqt_image_view
```
Pilih topik `/front_camera/image_raw/compressed` atau `/bottom_camera/image_raw/compressed`.

**Menjalankan QR Scanner:**
```bash
source /opt/ros/jazzy/setup.bash
python3 ~/TugasMagang/Tugas5_Gazebo/rov_bridge/Script/qr_scanner.py
```
> Pastikan tidak sedang berada di dalam Python `venv` agar `rclpy` dan `cv2` bawaan ROS 2 terbaca. Jika QR code berada di lantai kolam, ubah topik pada `qr_scanner.py` ke `/bottom_camera/image_raw/compressed`.

---

## Cara Menghentikan Semua Proses
```bash
pkill -f "gz sim"
pkill -f ardusub
pkill -f mavproxy
pkill -f mavros
pkill -f joy_node
pkill -f mavlink_bridge_node
pkill -f joy_to_manipulator
pkill -f qr_scanner.py
pkill -f rqt_image_view
```

---

## Kontrol Joystick

### A. Gerak ROV & Suction (`mavlink_bridge_node`)
- **Analog & D-pad (`ch1`–`ch6`):**
  - `axes[7]` (D-pad atas/bawah) → Pitch (`ch1`)
  - `axes[6]` (D-pad kiri/kanan) → Roll (`ch2`)
  - `axes[4]` → Throttle (naik/turun, `ch3`)
  - `-axes[3]` → Yaw (belok kiri/kanan, `ch4`)
  - `axes[1]` → Forward (maju/mundur, `ch5`)
  - `-axes[0]` → Lateral (geser kiri/kanan, `ch6`)
- **Tombol:**
  - `Btn 0` → ARM (`/mavros/cmd/arming`)
  - `Btn 1` → DISARM (`/mavros/cmd/arming`)
  - `Btn 2` → GRAB (`/model/membanyu/suction_attach` + `/model/membanyu/servo_cmd = 1.0`)
  - `Btn 3` → RELEASE (`/model/membanyu/suction_detach` + `/model/membanyu/servo_cmd = 0.0`)

### B. Manipulator (`joy_to_manipulator`)
Menggunakan `Btn 4–9` agar tidak bentrok dengan `Btn 0–3` milik `mavlink_bridge_node`:
- `Btn 4` / `Btn 5` → `arm_joint_1` (Bahu `+` / `-`, limit `-2.0 .. 2.0 rad`)
- `Btn 6` / `Btn 7` → `arm_joint_2` (Siku `+` / `-`, limit `-2.75 .. 2.75 rad`)
- `Btn 8` / `Btn 9` → `servo_joint` (Pergelangan / Gripper `+` / `-`, limit `-2.0 .. 2.0 rad`)

> **Catatan 6 Thruster:** Semua channel (`ch1`–`ch6`) sudah terbuka di `mavlink_bridge_node.cpp`. Namun, karena model `membanyu` menggunakan **6 thruster** dengan frame `vectored`, gerakan **Throttle, Yaw, Forward, Lateral, dan Roll** dapat langsung dikendalikan secara independen, sedangkan **Pitch** memerlukan konfigurasi **8 thruster (`vectored-6dof`)** atau *custom frame* ArduSub agar aktif penuh.
>
> Untuk mengecek indeks tombol/axis joystick jika berbeda, jalankan `ros2 topic echo /joy`.

---

## Troubleshooting

1. **ROV dan manipulator sama-sama tidak bergerak & log `mavlink_bridge_node` kosong**
   - **Penyebab:** Joystick belum terdeteksi Linux (`/dev/input/js*` tidak ada) sehingga `/joy` tidak mengirim data.
   - **Solusi:** Cek dengan `ls -l /dev/input/js*`. Cabut-colok kabel/dongle USB atau ubah mode stik (XInput/DInput). Jika belum muncul, jalankan `sudo modprobe joydev` lalu restart `joy_node`.

2. **MAVROS tidak terhubung ke ArduSub SITL (`mode_sent=False` / `success=False`)**
   - **Solusi:** Tambahkan output `output add 127.0.0.1:14551` di konsol MAVProxy, lalu jalankan MAVROS dengan `fcu_url:=udp://127.0.0.1:14551@`.

3. **Error `Duplicate package names not supported: rov_bridge` saat `colcon build`**
   - **Penyebab:** Terdapat `rov_bridge` di `Tugas3_ArduSub/` dan `Tugas5_Gazebo/`.
   - **Solusi:** Jalankan `touch ~/TugasMagang/Tugas3_ArduSub/COLCON_IGNORE` atau build dengan `colcon build --base-paths Tugas5_Gazebo`.

4. **Robot di Gazebo tidak bergerak / hanya "ngangguk" sebentar saat dikendalikan joystick**
   - **Penyebab:** Sisa proses lama di background, urutan startup tidak sinkron, atau `joy_node` berhenti mengirim data saat stick ditahan.
   - **Solusi:** Jalankan `pkill` pada proses lama, nyalakan berurutan (**Gazebo → SITL → MAVROS → `joy_node` → `mavlink_bridge_node` → `joy_to_manipulator`**), dan pastikan `joy_node` memakai `-p autorepeat_rate:=20.0`.

5. **Arah kiri–kanan joystick terbalik (mirror)**
   - **Penyebab:** Tanda (sign) pada mapping axis kiri–kanan di `mavlink_bridge_node.cpp` terbalik.
   - **Solusi:** Balik tanda `-` pada `joy->axes[3]` (yaw) dan/atau `joy->axes[0]` (lateral), lalu jalankan `colcon build --base-paths Tugas5_Gazebo --packages-select rov_bridge` dan restart `mavlink_bridge_node` saja.
