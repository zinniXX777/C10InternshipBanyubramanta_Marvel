# Dokumentasi Magang Banyubramanta ITS — Divisi Programming

Repository pengerjaan seluruh modul dan **Final Project Individu** **Magang Banyubramanta ITS (Divisi Programming)** pada lingkungan **Ubuntu 24.04**, **ROS 2 Jazzy Jalisco**, dan **Gazebo Harmonic**.

## 1. Identitas Diri

- **Nama:** Marvel Roland Manalu
- **NRP:** 5023261037
- **Jurusan / Fakultas:** Teknik Biomedik — FTEIC, ITS Surabaya
- **Divisi Magang:** Programming — Banyubramanta ITS

## 2. Gambaran Arsitektur Sistem (Integrasi FP Individu)

```text
Joystick → joy_node ─┬→ mavlink_bridge_node (rov_bridge) → MAVROS → ArduSub SITL → Gazebo (Membanyu)
                     │        ├→ /mavros/rc/override (ch1–ch6)
                     │        ├→ /mavros/cmd/arming (ARM/DISARM)
                     │        └→ /model/membanyu/servo_cmd, suction_attach, suction_detach
                     │
                     └→ joy_to_manipulator (manipulator_teleop) → Gazebo (Membanyu)
                              ├→ /model/membanyu/arm_joint_1_cmd (Bahu)
                              ├→ /model/membanyu/arm_joint_2_cmd (Siku)
                              └→ /model/membanyu/servo_cmd (Pergelangan / Gripper)

Kamera Gazebo → /front_camera/image_raw/compressed → rqt_image_view / qr_scanner.py (OpenCV)
```

## 3. Dependensi Umum

- Ubuntu 24.04 LTS & **ROS 2 Jazzy Jalisco**
- **Gazebo Harmonic** & `ardupilot_gazebo`
- **ArduSub SITL** (`~/ardupilot/ArduSub`)
- Paket ROS 2: `ros-jazzy-joy`, `ros-jazzy-mavros`, `ros-jazzy-mavros-extras`, `ros-jazzy-behaviortree-cpp`, `ros-jazzy-turtlesim`, `ros-jazzy-generate-parameter-library`, `ros-jazzy-ros-gz-bridge`
- **Python 3** + `opencv-python` (`cv2`) & `numpy` (untuk `qr_scanner.py`)

## 4. Struktur Repository & Penjelasan Tiap Tugas/Package

```text
TugasMagang/
├── README.md
├── Tugas1_ROS2/
│   ├── README.md
│   └── controller/               # Node teleop joystick → /cmd_vel dengan fitur arming & watchdog
├── Tugas2_Arsitektur/
│   ├── README.md
│   └── flowchart_Arsitektur.png  # Diagram aliran data naik/turun sistem ROV/AUV
├── Tugas3_ArduSub/
│   ├── README.md
│   └── rov_bridge/               # Bridge awal MAVROS RC override (diberi COLCON_IGNORE)
├── Tugas4_BehaviourTree/
│   ├── README.md
│   └── turtlesim_bt_tutorial/    # Implementasi Behavior Tree (E-Stop, Low Battery, Patrol)
├── Tugas5_Gazebo/
│   ├── README.md
│   ├── banyu_description/        # Model 3D robot (membanyu), world/arena, & sim.launch.py
│   ├── manipulator_teleop/       # Node kontrol 3 sendi manipulator (Btn 4–9)
│   ├── rov_bridge/               # mavlink_bridge_node.cpp + Script/qr_scanner.py
│   ├── box.sdf
│   ├── box_netral.sdf
│   ├── kapsul.sdf
│   └── vaquita.xacro             # Model latihan Tugas 5 (sebelum beralih ke membanyu di FP)
└── FP_Individu/
    └── README.md                 # Panduan lengkap instalasi, build, & menjalankan FP Individu
```

| Folder | Topik & Penjelasan Singkat | Dokumentasi |
| :--- | :--- | :--- |
| [`Tugas1_ROS2/`](Tugas1_ROS2/README.md) | ROS 2 Jazzy (`controller`): teleop joystick ke `/cmd_vel` dengan *arm/disarm* dan *watchdog timeout*. | [Google Drive](https://drive.google.com/drive/folders/10PgacZvwi5cF22vno2vj-OR2JCpzjTnj?usp=drive_link) |
| [`Tugas2_Arsitektur/`](Tugas2_Arsitektur/README.md) | Arsitektur ROV/AUV: diagram aliran data sensor/telemetri & perintah kontrol hingga thruster. | `flowchart_Arsitektur.png` |
| [`Tugas3_ArduSub/`](Tugas3_ArduSub/README.md) | ArduSub, QGroundControl, dan MAVROS (`rov_bridge`): komunikasi MAVLink & *RC override*. | [Google Drive](https://drive.google.com/drive/folders/1f1s-dosBEbthkyddI8bhrZylXGc4dml9?usp=drive_link) |
| [`Tugas4_BehaviourTree/`](Tugas4_BehaviourTree/README.md) | Behavior Tree (`turtlesim_bt_tutorial`): misi otonom reaktif (`EmergencyStop`, `ReturnToHome`, `Patrol`). | [Google Drive](https://drive.google.com/drive/folders/1LMva4s0CnXQUU7t3HK31Dt-S3becPBpi?usp=drive_link) |
| [`Tugas5_Gazebo/`](Tugas5_Gazebo/README.md) | Simulasi Gazebo Harmonic: uji *buoyancy*, bridge kamera, & paket simulasi lengkap. | [Google Drive](https://drive.google.com/drive/folders/1FpRD3i5eiycp19_ZOqj-TkfBHD2lMO0j?usp=drive_link) |
| [`FP_Individu/`](FP_Individu/README.md) | **Final Project Individu:** integrasi penuh simulasi Mini-ROV `membanyu`, manipulator, ArduSub SITL, MAVROS, & OpenCV QR Scanner. | *[Google Drive](https://drive.google.com/drive/folders/1FpRD3i5eiycp19_ZOqj-TkfBHD2lMO0j?usp=drive_link)
* |

## 5. Langkah Build Singkat (`colcon build`)

Di dalam repo terdapat dua package bernama **`rov_bridge`** (`Tugas3_ArduSub/rov_bridge` dan `Tugas5_Gazebo/rov_bridge`). Untuk mem-build simulasi Gazebo tanpa error *duplicate package names*:

```bash
cd ~/TugasMagang
touch Tugas3_ArduSub/COLCON_IGNORE   # cukup sekali
source /opt/ros/jazzy/setup.bash
colcon build --base-paths Tugas5_Gazebo
source install/setup.bash
```

## 6. How to Run

Panduan lengkap langkah instalasi dependensi, menjalankan simulasi akhir (`membanyu` + ArduSub SITL + MAVROS + `manipulator_teleop` + QR scanner), serta *troubleshooting* tersedia di [`FP_Individu/README.md`](FP_Individu/README.md).
