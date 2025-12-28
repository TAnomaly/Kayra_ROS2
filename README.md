# ROS2 AMR Geliştirme El Kitabı - Tutorial Repository

Bu repository, ROS2 ile Otonom Mobil Robot (AMR) geliştirme sürecini öğrenmek için hazırlanmış kapsamlı bir tutorial paketidir.

## 📋 İçerik

- **amr_description**: Robot URDF/Xacro modeli
- **amr_gazebo**: Gazebo simülasyon ortamı
- **amr_slam**: slam_toolbox ile haritalama
- **amr_navigation**: Nav2 ile navigasyon
- **amr_control**: Odometri hesaplama düğümü

## 🚀 Hızlı Başlangıç

### Gereksinimler

- Ubuntu 24.04
- ROS2 Jazzy
- Gazebo Harmonic

### Kurulum

```bash
# Workspace'e git
cd ~/ros2_ders_olusum

# Bağımlılıkları yükle
rosdep install --from-paths src --ignore-src -r -y

# Derle
colcon build --symlink-install

# Source
source install/setup.bash
```

### Simülasyonu Başlat

```bash
# Terminal 1: Gazebo + Robot
ros2 launch amr_gazebo gazebo.launch.py

# Terminal 2: SLAM (haritalama için)
ros2 launch amr_slam slam.launch.py

# Terminal 3: Teleop (robotu sürmek için)
ros2 run teleop_twist_keyboard teleop_twist_keyboard
```

### Navigasyon (harita oluşturduktan sonra)

```bash
# Haritayı kaydet
ros2 run nav2_map_server map_saver_cli -f ~/my_map

# Navigasyonu başlat
ros2 launch amr_navigation navigation.launch.py map:=~/my_map.yaml
```

## 📖 Dokümantasyon

Detaylı teori için: [docs/ros2_teori.md](docs/ros2_teori.md)

## 📁 Paket Yapısı

```
ros2_ders_olusum/
├── src/amr_tutorial/
│   ├── amr_description/     # Robot modeli
│   │   ├── urdf/           # URDF/Xacro dosyaları
│   │   ├── launch/         # Display launch
│   │   └── rviz/           # RViz config
│   ├── amr_gazebo/          # Simülasyon
│   │   ├── worlds/         # Gazebo dünyaları
│   │   ├── config/         # Bridge config
│   │   └── launch/         # Simülasyon launch
│   ├── amr_slam/            # Haritalama
│   │   ├── config/         # slam_toolbox params
│   │   └── launch/         # SLAM launch
│   ├── amr_navigation/      # Navigasyon
│   │   ├── config/         # Nav2 params
│   │   └── launch/         # Nav launch
│   └── amr_control/         # Kontrol
│       ├── src/            # C++ kaynak
│       └── launch/         # Odometry launch
└── docs/
    └── ros2_teori.md       # Teori dökümanı
```

## 🔧 Önemli Topic'ler

| Topic | Tip | Açıklama |
|-------|-----|----------|
| `/cmd_vel` | geometry_msgs/Twist | Hız komutu |
| `/odom` | nav_msgs/Odometry | Odometri |
| `/scan` | sensor_msgs/LaserScan | LiDAR taraması |
| `/map` | nav_msgs/OccupancyGrid | Harita |
| `/tf` | tf2_msgs/TFMessage | Transform |

## 📝 Lisans

MIT License
