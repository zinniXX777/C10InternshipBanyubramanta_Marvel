# Tugas 5 — Simulasi Robot Bawah Air dengan Gazebo Harmonic

Dokumentasi pengerjaan modul **Gazebo** untuk **Magang Banyubramanta — Divisi Programming** pada lingkungan **Ubuntu 24.04**, **ROS 2 Jazzy Jalisco**, dan **Gazebo Harmonic**.

## Identitas Singkat

- **Nama:** Marvel Roland Manalu
- **NRP:** 5023261037
- **Folder Dokumentasi (Screenshot & Video — Google Drive):** https://drive.google.com/drive/folders/1FpRD3i5eiycp19_ZOqj-TkfBHD2lMO0j?usp=drive_link

## Struktur Folder

```text
Tugas5_Gazebo/
├── README.md
├── banyu_description/
├── manipulator_teleop/
├── rov_bridge/
├── box.sdf
├── box_netral.sdf
├── kapsul.sdf
└── vaquita.xacro
```

> **Catatan Build di `~/TugasMagang`:** Karena terdapat nama package `rov_bridge` yang sama di `Tugas3_ArduSub/`, gunakan perintah berikut saat build dari root repo:
> ```bash
> touch ~/TugasMagang/Tugas3_ArduSub/COLCON_IGNORE
> colcon build --base-paths Tugas5_Gazebo
> source install/setup.bash
> ```
> Untuk panduan menjalankan simulasi lengkap beserta kontrol manipulator (`joy_to_manipulator`, `Btn 4–9`), lihat [`../FP_Individu/README.md`](../FP_Individu/README.md).

## Bagian Dasar (Tanpa Workspace Tim)

### 1. Uji `box.sdf` (Massa 23.0 kg) di Kedalaman 0.5 m

- **Dimensi kotak:** `0.4 × 0.3 × 0.2 m`
- **Volume:** $V = 0.4 \times 0.3 \times 0.2 = 0.024\text{ m}^3$
- **Massa air tawar yang dipindahkan** ($\rho = 1000\text{ kg/m}^3$): $m_{\text{air}} = 1000 \times 0.024 = 24.0\text{ kg}$
- **Massa kotak:** `23.0 kg`
- **Analisis:** Karena $m_{\text{kotak}} < m_{\text{air}}$ ($23.0\text{ kg} < 24.0\text{ kg}$), gaya apung lebih besar daripada gaya berat (**apung positif** sebesar $\approx +1.0\text{ kgf}$), sehingga kotak **naik ke permukaan**.

### 2. Modifikasi `box.sdf` Menjadi Melayang Netral (`box_netral.sdf`, Massa 24.0 kg)

Agar kotak melayang netral (*neutrally buoyant*), massa disamakan dengan massa air yang dipindahkan:

```xml
<mass>24.0</mass>
```

Dengan massa `24.0 kg`, gaya berat sama dengan gaya apung sehingga kotak diam di kedalaman tempat ia dimunculkan (tidak naik dan tidak tenggelam).

- **Bukti Dokumentasi (Screenshot `kotak` & `kotak_netral`):** Tersimpan di Google Drive (`Tugas1_2_Buoyancy.png`).

### 3. Model Baru `kapsul.sdf` (Silinder Apung Positif Ringan)

Model `kapsul.sdf` dibuat sebagai satu link `body` berbentuk silinder dengan parameter:
- **Jari-jari ($r$):** `0.1 m`
- **Panjang ($l$):** `0.5 m`
- **Volume:** $V = \pi r^2 l = \pi (0.1)^2 (0.5) \approx 0.01571\text{ m}^3$
- **Massa air yang dipindahkan:** $\approx 15.71\text{ kg}$
- **Massa kapsul:** `15.4 kg` (apung positif ringan $\approx +0.31\text{ kgf}$)

- **Bukti Dokumentasi (Screenshot `kapsul`):** Tersimpan di Google Drive (`Tugas3_Kapsul.png`).

### 4. Perbedaan SDF, URDF, dan XACRO

| Format | Kegunaan Utama | Kapan Dipakai |
| :--- | :--- | :--- |
| **SDF** | Format asli Gazebo untuk mendeskripsikan **world** maupun **model** (termasuk plugin langsung di dalam `<model>`). | Saat membuat file world simulasi (`world.sdf`) atau model objek statis/sederhana (`box.sdf`, `kapsul.sdf`). |
| **URDF** | Format standar ROS untuk mendeskripsikan **robot** (`<link>` dan `<joint>`); pengaturan khusus Gazebo dibungkus dalam tag `<gazebo>`. | Saat butuh deskripsi robot standar ROS yang sederhana dan tidak banyak pengulangan. |
| **XACRO** | Versi pengembangan URDF yang mendukung **macro, variabel, dan include**. | Saat mendeskripsikan robot kompleks seperti `vaquita.xacro` (misalnya 6 thruster yang dibuat dari satu macro agar ringkas dan mudah dirawat). |

## Bagian Lanjutan (Dengan Workspace Tim)

### 5. Perubahan Massa `base_link` pada `membanyu.xacro`

- **Massa awal `base_link`:** **`22.13 kg`** (volume kotak *collision* $0.3 \times 0.25 \times 0.3 = 0.0225\text{ m}^3$, kondisi awal apung positif ringan $\approx +0.3\text{ kgf}$).
- **Perubahan pengujian:** Massa `base_link` ditambah (misalnya `+2 kg` menjadi `24.13 kg`) untuk mengamati kondisi apung negatif.
- **Dampak perilaku robot:** Berat total robot menjadi lebih besar daripada gaya apung air yang dipindahkan (*negative buoyancy*). Akibatnya robot cenderung **tenggelam** saat tanpa dorongan vertikal, sehingga **thruster vertikal (thruster 5 & 6)** harus bekerja lebih keras terus-menerus untuk menahan kedalaman (*depth hold* / melayang di tempat).
- **Bukti Dokumentasi:** Tersimpan di Google Drive (video robot tenggelam).

### 6. Bridge Kamera Depan ke ROS 2 (`ros_gz_bridge`)

Topic kamera dijembatani ke ROS 2 sehingga dapat dilihat di `rqt_image_view` dan dicek frekuensinya dengan `ros2 topic hz`:
- **Rata-rata publish rate terukur:** `11.86–12.07 Hz`
- **Bukti Dokumentasi (`rqt_image_view` & `ros2 topic hz`):** Tersimpan di Google Drive (`Tugas6_Front_Camera.png`, `Tugas6_Topic_Hz.png`).

### 7. Praktek 2 Lengkap (Gazebo + ArduSub SITL + MAVROS)

Pengujian dijalankan dengan urutan: **Gazebo → ArduSub SITL (`-f vectored --model JSON`) → MAVROS → set mode `MANUAL` & arming**.

- **Hasil verifikasi `/mavros/state`:** `connected: true`, `mode: MANUAL`, lalu berubah dari `armed: false` menjadi `armed: true` setelah pemanggilan `/mavros/cmd/arming`.
- **Bukti Dokumentasi (Screenshot `/mavros/state` & Video gerak maju 5 detik):** Tersimpan di Google Drive.

## Jawaban Pertanyaan

1. **Kenapa *collision* robot dibuat berupa kotak, bukan mesh yang sama dengan visual?**
   Karena mesh visual yang rumit sering gagal dihitung volumenya secara akurat oleh plugin `Buoyancy`, serta membuat perhitungan tumbukan antar-mesh menjadi jauh lebih berat dan mudah bergetar. Dengan bentuk primitif kotak (`0.3 × 0.25 × 0.3 m`), volumenya pasti (`0.0225 m³`) sehingga gaya apung dan simulasi fisika lebih stabil.

2. **Apa yang terjadi kalau frame di Gazebo (susunan thruster) tidak cocok dengan frame yang dipilih di ArduSub?**
   Perhitungan *motor mixing* dari ArduSub tidak akan sesuai dengan posisi dan arah thruster fisik di Gazebo. Akibatnya gerakan robot menjadi salah atau tidak terkendali (misalnya perintah maju justru membuat robot berputar atau miring).

3. **Kenapa topic kamera di Gazebo tidak langsung muncul di ROS 2?**
   Karena Gazebo dan ROS 2 menggunakan sistem komunikasi/middleware yang berbeda. Diperlukan **`ros_gz_bridge`** (`parameter_bridge`) untuk menerjemahkan tipe pesan dan meneruskan topic dari Gazebo (`gz.msgs.Image`) ke ROS 2 (`sensor_msgs/msg/Image`).

## Troubleshooting

| Kendala | Penyebab | Solusi |
| :--- | :--- | :--- |
| Plugin `ArduPilotPlugin` tidak ditemukan | `GZ_SIM_SYSTEM_PLUGIN_PATH` belum mengarah ke folder build `ardupilot_gazebo` | Export `GZ_SIM_SYSTEM_PLUGIN_PATH=$HOME/ardupilot_gazebo/build:${GZ_SIM_SYSTEM_PLUGIN_PATH}` lalu jalankan `source ~/.bashrc`. |
| SITL tidak menerima data sensor | Urutan menjalankan terbalik | Jalankan Gazebo terlebih dahulu, baru jalankan `sim_vehicle.py` dan MAVROS. |
| Topic kamera tidak muncul di `rqt_image_view` | Bridge belum jalan atau nama topic berbeda | Pastikan `ros_gz_bridge` aktif dan samakan nama topic di Gazebo (`gz topic -l`) dengan ROS 2. |