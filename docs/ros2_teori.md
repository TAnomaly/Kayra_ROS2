# ROS2 ile AMR Geliştirme El Kitabı

---

## Fihrist

1. [Önsöz – Amaç](#1-önsöz--amaç)
2. [Konumlama](#2-konumlama)
3. [Modelleme (URDF)](#3-modelleme-urdf)
4. [Simülasyon (Gazebo)](#4-simülasyon-gazebo)
5. [Haritalama (slam_toolbox)](#5-haritalama-slam_toolbox)
6. [Navigasyon (nav2)](#6-navigasyon-nav2)
7. [Simülasyon vs Gerçeklik](#7-simülasyon-vs-gerçeklik)

---

## 1. Önsöz – Amaç

Bu el kitabı, ROS2 altyapısı kullanılarak otonom mobil robot (AMR) geliştirme sürecini profesyonel ve sistematik bir şekilde öğrenmek isteyen mühendisler, öğrenciler ve araştırmacılar için hazırlanmıştır.

**Temel hedefler:**
- AMR geliştirirken ihtiyaç duyulan temel teorik kavramları aktarmak
- ROS2 ekosisteminin AMR'lerle ilişkili bileşenlerini tanıtmak
- Uygulamaya yönelik, tek kaynaktan izlenebilir bir referans sunmak
- Simülasyonda bir AMR'yi tasarlamak ve test etmek
- Gerçek robot üzerinde kullanılabilecek bilgi temeli oluşturmak

---

## 2. Konumlama

Konumlama (*localization*), bir robotun uzayda hangi pozisyonda ve hangi yönelimde bulunduğunun ölçülmesi ve hesaplanması sürecidir.

### 2.1 Temel Kavramlar

#### Frame (Çerçeve)
Bir frame, uzayda bir referans noktasıdır. Her sensör, her robot parçası ve robotun kendisi bir frame ile temsil edilir.

#### Transform (Dönüşüm)
Transform, iki frame arasındaki göreli konum ve yönelim farkını ifade eder:
- **Pozisyon (position):** x, y, z
- **Oryantasyon (orientation):** x, y, z, w (quaternion)

### 2.2 Frame Ağacı (TF Tree)

ROS2'de tüm frame'ler hiyerarşik bir ağaç yapısı oluşturur:
- Bir frame'in **yalnızca bir ebeveyni** olabilir
- **Birden fazla çocuğu** olabilir

Bu yapı sayesinde robotun herhangi iki frame'i arasındaki konum, aradaki zincir takip edilerek hesaplanabilir.

---

## 3. Modelleme (URDF)

URDF (Unified Robot Description Format), XML tabanlı bir format olup robotun:
- Geometrisini
- Eklemlerini
- Kütle ve atalet özelliklerini
- Çarpışma modellerini
- Görsel temsilini tanımlar

### 3.1 Link ve Joint

**Link:** Robotun fiziksel parçalarını temsil eder (gövde, tekerlek, kol segmenti).

**Joint:** İki link arasındaki mekanik bağı ve hareket ilişkisini tanımlar.

### 3.2 Link Yapısı

Bir link üç temel bileşenden oluşur:

1. **Visual:** Görsel temsil (simülasyon/görselleştirme için)
2. **Collision:** Çarpışma geometrisi (fizik motoru için)
3. **Inertial:** Kütle ve atalet bilgileri

### 3.3 Joint Türleri

| Tür | Açıklama |
|-----|----------|
| **fixed** | Sabit eklem, hareket yok |
| **continuous** | Sınırsız dönüş (tekerlek) |
| **revolute** | Sınırlı dönüş |
| **prismatic** | Doğrusal hareket |

### 3.4 Xacro

Xacro, URDF'i makrolar ve değişkenler aracılığıyla modülerleştiren bir ön işlemcidir:
- Tekrarlayan blokları makro olarak tanımla
- Parametreleri merkezi tut
- Koşullu içerik üret

---

## 4. Simülasyon (Gazebo)

### 4.1 Gazebo Sim vs Classic

- **Gazebo Classic:** Eski nesil, artık aktif geliştirilmiyor
- **Gazebo Sim (Ignition):** Modern, modüler mimari, ROS2 ile temiz entegrasyon

### 4.2 SDF ve URDF

Gazebo temel olarak SDF kullanır. URDF modelleri otomatik olarak SDF'e dönüştürülür.

URDF içinde `<gazebo>` etiketleri ile Gazebo'ya özgü özellikler eklenebilir.

### 4.3 Gazebo-ROS Bağlantısı

Gazebo kendi iletişim sistemini kullanır. ROS2 ile bağlantı için:
- **ros_gz_sim:** Gazebo başlatma ve entity yönetimi
- **ros_gz_bridge:** Topic/service köprüleme

### 4.4 Temel Pluginler

| Plugin | Görev |
|--------|-------|
| DiffDrive | Diferansiyel sürüş kontrolü |
| JointStatePublisher | Eklem durumlarını yayınla |
| OdometryPublisher | Odometri hesapla ve yayınla |

### 4.5 Sensörler

Sensörlerin çalışması için **sensör sistem plugini** gerekir:
```xml
<plugin filename="gz-sim-sensors-system" name="gz::sim::systems::Sensors">
  <render_engine>ogre2</render_engine>
</plugin>
```

---

## 5. Haritalama (slam_toolbox)

### 5.1 SLAM Nedir?

SLAM (Simultaneous Localization and Mapping): Aynı anda konum tahmini ve harita oluşturma.

### 5.2 slam_toolbox Özellikleri

- 2D LIDAR tabanlı SLAM
- Pose graph optimizasyonu
- Loop closure desteği
- Occupancy grid map çıktısı

### 5.3 Çalışma Modları

| Mod | Amaç |
|-----|------|
| mapping | Yeni harita oluştur |
| localization | Mevcut haritada konumlan |

### 5.4 Kritik Parametreler

```yaml
slam_toolbox:
  ros__parameters:
    odom_frame: odom
    map_frame: map
    base_frame: base_footprint
    scan_topic: /scan
    resolution: 0.05
    max_laser_range: 12.0
    do_loop_closing: true
```

---

## 6. Navigasyon (nav2)

### 6.1 Nav2 Bileşenleri

1. **Map Server:** Haritayı sağlar
2. **AMCL:** Parçacık filtresi ile konumlama
3. **Planner:** Global yol planlama
4. **Controller:** Anlık hız kontrolü
5. **Costmap:** Engel haritaları
6. **Behavior Tree:** Navigasyon akış yönetimi

### 6.2 Costmap Türleri

- **Global Costmap:** Tüm harita, uzun vadeli planlama
- **Local Costmap:** Robot çevresi, dinamik engeller

### 6.3 AMCL Çalışma Prensibi

1. Particle'lar dağıtılır
2. Robot hareket ettikçe particle'lar güncellenir
3. LiDAR ile harita karşılaştırılır
4. İyi particle'lar çoğaltılır, kötüler elenir
5. Zamanla konum netleşir

---

## 7. Simülasyon vs Gerçeklik

### 7.1 Temel Farklar

| Simülasyon | Gerçeklik |
|------------|-----------|
| Plugin motor kontrolü | Driver yazılımı gerekli |
| İdeal odometri | Encoder okuma ve hesaplama |
| Sanal sensör | Sensör sürücüsü gerekli |

### 7.2 Sistem Mimarisi

```
┌─────────────────────────────────────────────────────┐
│                   ÜST SİSTEM                        │
│  ┌─────────┐  ┌─────────┐  ┌─────────────────────┐  │
│  │  SLAM   │  │  Nav2   │  │ Robot State Pub.    │  │
│  └────┬────┘  └────┬────┘  └─────────┬───────────┘  │
│       │            │                 │              │
│       └────────────┴─────────────────┘              │
│                    │                                │
│              ┌─────┴─────┐                          │
│              │  /odom    │                          │
│              │  /scan    │                          │
│              │  /cmd_vel │                          │
│              └─────┬─────┘                          │
└────────────────────┼────────────────────────────────┘
                     │
┌────────────────────┼────────────────────────────────┐
│                    │      ALT SİSTEM                │
│              ┌─────┴─────┐                          │
│              │ micro-ROS │                          │
│              └─────┬─────┘                          │
│                    │                                │
│    ┌───────────────┼───────────────┐                │
│    │               │               │                │
│  ┌─┴──┐         ┌──┴──┐         ┌──┴──┐             │
│  │PWM │         │Enc. │         │Sens.│             │
│  │Ctrl│         │Read │         │Read │             │
│  └─┬──┘         └──┬──┘         └──┬──┘             │
│    │               │               │                │
│  ┌─┴──┐         ┌──┴──┐         ┌──┴──┐             │
│  │Mtr │         │Encd │         │LiDAR│             │
│  └────┘         └─────┘         └─────┘             │
└─────────────────────────────────────────────────────┘
```

### 7.3 Odometri Hesaplaması

Diferansiyel sürüşte odometri formülleri:

**Eğik hareket (d_l ≠ d_r):**

```
α = (d_r - d_l) / L
r = (L/2) * (d_l + d_r) / (d_r - d_l)

x₁ = x₀ + r * [cos(θ₀ + α) - cos(θ₀)]
y₁ = y₀ + r * [sin(θ₀ + α) - sin(θ₀)]
θ₁ = θ₀ + α
```

**Düz hareket (d_l ≈ d_r):**

```
d_center = (d_l + d_r) / 2

x₁ = x₀ + d_center * cos(θ₀)
y₁ = y₀ + d_center * sin(θ₀)
θ₁ = θ₀
```

Burada:
- d_l, d_r: Sol ve sağ teker mesafeleri
- L: Tekerlek aralığı
- α: Açı değişimi
- r: Dönüş yarıçapı

### 7.4 Gerçek Robotta Parametre Ayarları

**slam_toolbox için:**
```yaml
use_sim_time: false  # Simülasyonda true
max_laser_range: <gerçek_lidar_menzili>
scan_topic: <gerçek_lidar_topic>
```

**Nav2 için:**
```yaml
footprint: "<gerçek_robot_boyutları>"
max_vel_x: <motor_kapasitesine_göre>
transform_tolerance: 0.2  # Gerçekte artırılmalı
```

### 7.5 Dikkat Edilmesi Gerekenler

- `use_sim_time` parametresi simülasyonda `true`, gerçekte `false`
- Tekerlek yarıçapı ve aralığı doğru girilmeli
- Zaman damgaları senkronize olmalı
- Encoder seçiminde çift kanallı tercih edilmeli
- Odometri hesaplama frekansı yüksek tutulmalı

---

## Kaynaklar

- [ROS2 Dokümantasyonu](https://docs.ros.org/)
- [Gazebo Sim](https://gazebosim.org/docs)
- [Nav2 Dokümantasyonu](https://docs.nav2.org/)
- [slam_toolbox](https://github.com/SteveMacenski/slam_toolbox)
