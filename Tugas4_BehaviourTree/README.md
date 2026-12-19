# Tugas 4 — Behavior Tree (`turtlesim_bt_tutorial` & `auv_mission_bt`)

Dokumentasi pengerjaan modul **Behavior Tree** untuk **Magang Banyubramanta — Divisi Programming** pada lingkungan **Ubuntu 24.04** dengan **ROS 2 Jazzy Jalisco**.

## Identitas Singkat

- **Nama:** Marvel Roland Manalu
- **NRP:** 5023261037
- **Link Dokumentasi (Screenshot / Video):** https://drive.google.com/drive/folders/1LMva4s0CnXQUU7t3HK31Dt-S3becPBpi?usp=drive_link

## Inti Materi & Prasyarat Penting

- **Behavior Tree (`BehaviorTree.CPP` v4 + `BehaviorTree.ROS2`):** Framework berbasis pohon (*tree*) untuk mengatur urutan eksekusi tugas, *safety gating*, dan pembatalan aksi secara reaktif (*preemption*).
- **Empat Wrapper `BehaviorTree.ROS2`:**
  - `RosTopicSubNode` → Subscriber topic (node kondisi)
  - `RosTopicPubNode` → Publisher topic
  - `RosServiceNode` → Service client
  - `RosActionNode` → Action client asinkron (mengembalikan `RUNNING` dan mendukung *cancel goal* saat di-*halt*)
- **Prasyarat Submodule:** Repository ini hanya menyimpan paket `turtlesim_bt_tutorial`. Untuk melakukan build, pastikan submodule resmi [`BehaviorTree/BehaviorTree.ROS2`](https://github.com/BehaviorTree/BehaviorTree.ROS2) sudah diinisialisasi di dalam folder `src/` workspace (`BehaviourTree/src/BehaviorTree.ROS2`).

## Struktur Package

```text
turtlesim_bt_tutorial/
├── CMakeLists.txt
├── package.xml
├── src/
│   ├── basic_bt.cpp
│   ├── turtle_bt.cpp
│   └── auv_mission_bt.cpp
└── trees/
    ├── basic_tree.xml
    ├── patrol_tree.xml
    └── auv_mission_tree.xml
```

## Penjelasan Implementasi `auv_mission_bt`

Program **`auv_mission_bt`** menjalankan Behavior Tree **`AUVMission`** (`trees/auv_mission_tree.xml`) pada frekuensi tick **100 Hz** (`sleep 10 ms`) serta mempublikasikan status tree dan Blackboard ke **Groot2** melalui port **`1667`**.

Root menggunakan `<KeepRunningUntilFailure>` yang membungkus `<ReactiveFallback name="MissionPriority">` agar prioritas lebih tinggi selalu dievaluasi ulang setiap siklus dan dapat langsung membatalkan (*preempt*) aksi pada prioritas lebih rendah.

### Urutan Prioritas Misi

| Prioritas | Branch di XML | Kondisi / Trigger | Aksi & Warna Pena |
| :---: | :--- | :--- | :--- |
| **1** | `EmergencyStopBranch` | `/emergency_stop` = `true` (default `false`) | *Preempt* aksi aktif, kirim kecepatan `0.0` ke `/turtle1/cmd_vel`, ubah pena **kuning** (`255, 255, 0`). Kembali ke misi saat menerima `false`. |
| **2** | `ReturnToHomeBranch` | `/battery_level` `<= 20.0` (default `100.0`) | Ubah pena **biru** (`0, 120, 255`). Hitung arah `{home_theta}` menuju `(5.5, 5.5)`, rotasi & gerak maju hingga jarak `< 0.5`, lalu berhenti (*hold at home*). Kembali patroli jika baterai `> 20.0`. |
| **3** | `PatrolAndRecovery` | Aman & baterai `> 20.0` | Patroli persegi di dalam geofence (`margin="2.0"`) dengan pena **hijau** (`0, 255, 0`). Jika keluar batas geofence, ubah pena **merah** (`255, 0, 0`) dan putar balik menuju area aman. |

### Pemetaan Node Behavior Tree ke Interface ROS 2

| Node BT | Tipe Wrapper | Topic / Service / Action | Peran |
| :--- | :--- | :--- | :--- |
| `IsEmergencyStop` | `RosTopicSubNode<std_msgs::msg::Bool>` | `/emergency_stop` | Memantau sinyal *kill-switch* (`SUCCESS` saat `true`). |
| `IsBatteryLow` | `RosTopicSubNode<std_msgs::msg::Float32>` | `/battery_level` | Memantau daya baterai terhadap `threshold="20.0"`. |
| `CheckAtHome` | `RosTopicSubNode<turtlesim::msg::Pose>` | `/turtle1/pose` | Menghitung jarak ke `(5.5, 5.5)` (`tolerance="0.5"`) dan menulis `{home_theta}` ke Blackboard. |
| `CheckNotOutOfBounds` | `RosTopicSubNode<turtlesim::msg::Pose>` | `/turtle1/pose` | Mendeteksi posisi di luar geofence (`margin="2.0"`) dan menulis `{escape_theta}` ke Blackboard. |
| `CheckPatrolStraight` | `RosTopicSubNode<turtlesim::msg::Pose>` | `/turtle1/pose` | Mendeteksi sudut patroli persegi dan menulis `{turn_theta}` ke Blackboard. |
| `DriveForward` | `RosTopicPubNode<geometry_msgs::msg::Twist>` | `/turtle1/cmd_vel` | Mempublikasikan kecepatan maju (`linear.x`) atau berhenti (`0.0`). |
| `SetPenColor` | `RosServiceNode<turtlesim::srv::SetPen>` | `/turtle1/set_pen` | Mengubah warna & ketebalan garis jejak Turtlesim. |
| `RotateTurtle` | `RosActionNode<turtlesim::action::RotateAbsolute>` | `/turtle1/rotate_absolute` | Memutar turtle secara asinkron menuju sudut target (`{home_theta}`, `{escape_theta}`, atau `{turn_theta}`). |

**Penggunaan Decorator XML:** Aksi `<RotateTurtle>` pada branch `BoundaryRecovery` dan `CornerTurn` dibungkus dengan `<Timeout msec="3000">` untuk mencegah action menggantung terlalu lama dan otomatis membatalkan goal jika melewati batas waktu.

## Prasyarat & Build

```bash
# 1. Install dependensi ROS 2 Jazzy
sudo apt update
sudo apt install -y \
  ros-jazzy-behaviortree-cpp \
  ros-jazzy-turtlesim \
  ros-jazzy-generate-parameter-library

# 2. Inisialisasi submodule BehaviorTree.ROS2 di dalam workspace
git submodule update --init --recursive

# 3. Build workspace (gunakan --symlink-install agar edit XML tidak perlu compile ulang)
source /opt/ros/jazzy/setup.bash
cd BehaviourTree
colcon build --symlink-install
source install/setup.bash
```

## Cara Menjalankan

### 1. Tutorial Dasar & Patroli (Opsional)

```bash
# Basic BT (tanpa ROS/Turtlesim)
ros2 run turtlesim_bt_tutorial basic_bt

# Patroli Geofence (butuh turtlesim_node)
ros2 run turtlesim turtlesim_node
ros2 run turtlesim_bt_tutorial turtle_bt
```

### 2. Misi Utama AUV (`auv_mission_bt`)

```bash
# Terminal 1 — Simulator Turtlesim
ros2 run turtlesim turtlesim_node

# Terminal 2 — Behavior Tree Misi AUV
source install/setup.bash
ros2 run turtlesim_bt_tutorial auv_mission_bt
```

Untuk memantau status eksekusi tree dan nilai Blackboard secara langsung, buka **Groot2** (mode **Monitor**) dan hubungkan ke `localhost` port **`1667`**.

## Skenario & Dokumentasi Pengujian

Jalankan perintah berikut di terminal ketiga saat `turtlesim_node` dan `auv_mission_bt` aktif:

```bash
# 1. Uji Geofence Recovery (teleport ke dekat dinding)
ros2 service call /turtle1/teleport_absolute turtlesim/srv/TeleportAbsolute "{x: 10.2, y: 5.5, theta: 0.0}"

# 2. Uji Low Battery -> Return-to-Home (pena biru, menuju 5.5, 5.5)
ros2 topic pub --once /battery_level std_msgs/msg/Float32 "{data: 15.0}"

# 3. Uji Emergency Stop saat sedang bergerak/berputar (berhenti instan, pena kuning)
ros2 topic pub --once /emergency_stop std_msgs/msg/Bool "{data: true}"

# 4. Uji Resume setelah Emergency Stop dilepas & baterai terisi kembali
ros2 topic pub --once /emergency_stop std_msgs/msg/Bool "{data: false}"
ros2 topic pub --once /battery_level std_msgs/msg/Float32 "{data: 80.0}"
```

## Catatan Penjelasan Konsep & Troubleshooting

* **Mengapa `SafePatrol` dan `MissionPriority` bisa membatalkan aksi secara instan?** Karena `ReactiveFallback` dan `ReactiveSequence` men-tick ulang kondisi berprioritas lebih tinggi di setiap siklus (`10 ms`). Begitu kondisi berubah (misalnya `/emergency_stop` menjadi `true`), node yang sedang `RUNNING` (termasuk `RotateTurtle`) langsung di-*halt* dan goal action-nya dibatalkan otomatis oleh `RosActionNode`.
* **Mengapa perlu `cached_pose_` di node subscriber?** `RosTopicSubNode` mengosongkan `last_msg` setelah setiap tick; menyimpan nilai terakhir menjaga agar status posisi/baterai/e-stop tidak hilang saat frekuensi tick (100 Hz) lebih cepat daripada frekuensi publish topic.

| Kendala | Penyebab | Solusi |
| :--- | :--- | :--- |
| Gagal menemukan `behaviortree_ros2` saat `colcon build` | Submodule `BehaviorTree.ROS2` belum diinisialisasi | Jalankan `git submodule update --init --recursive` lalu ulangi `colcon build`. |
| Perubahan pada `auv_mission_tree.xml` tidak berpengaruh | Workspace tidak di-build dengan `--symlink-install` | Build ulang dengan `colcon build --symlink-install` dan `source install/setup.bash`. |
| `std_msgs` error saat `rosdep` / build di mesin lain | `<depend>std_msgs</depend>` belum tercantum di `package.xml` | Tambahkan `<depend>std_msgs</depend>` pada `package.xml`. |
| Groot2 tidak menampilkan tree | Port salah atau `auv_mission_bt` belum berjalan | Pastikan mode **Monitor** di Groot2 mengarah ke `localhost:1667` saat node aktif. |