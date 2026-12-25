# PartScout: Verified Seed Data Specification

This file provides a **clean, uniform, authentic Pakistan-market PC hardware dataset** formatted specifically so an LLM agent or a C++ `seed.cpp` loader can parse and write every PartScout `.bin` file (`users.bin`, `products.bin`, `offers.bin`, `prices.bin`, `builds.bin`, `shares.bin`, and `config.bin`) with zero schema ambiguity.

## Instructions for the LLM Agent

1. Load every record below using the exact struct fields defined in `src/models.h` and binary helpers in `src/bin_utils.h` (`using namespace std;`).
2. After writing `products.bin`, `offers.bin`, and `prices.bin`, rebuild all in-memory indexes (`HashTable`, `Category Tree`, `BST`, `AVL Tree`, and per-product `Linked List`) so searches, price range queries, and compatibility checks work immediately.
3. For `users.bin`, hash every plaintext password using the project salt rule (`password + "PartScoutSalt"`) and store only the hash.
4. All prices (`basePrice`, `pricePKR`, and `totalPKR`) are normalized integers in Pakistani Rupees (PKR) with no commas or symbols.
5. Every product in Section 2 has at least one verified retailer offer in Section 3 (`offers.bin`) and one baseline snapshot in Section 4 (`prices.bin`).
6. All dates use uniform `YYYY-MM-DD` format for consistent parsing.
7. Every `basePrice` in `products.bin` strictly equals the lowest in-stock `pricePKR` from `offers.bin`.

---

## 1. Users (`data/users.bin`)

| username | passwordPlaintext | role | notes |
| :--- | :--- | :--- | :--- |
| `admin` | `Admin@PartScout2026` | `admin` | Admin Console login (`POST /api/admin/login`) |
| `ali_dev` | `DevRig#2026` | `user` | Owns `B102` (mid-range AM5 DDR5 dev + light gaming build) |
| `hamza_gamer` | `Clutch#5600` | `user` | Owns `B101` (budget AM4 DDR4 1080p gaming build) |

---

## 2. Products (`data/products.bin`)

Every table below uses the **exact same 11 columns**:
`id | brand | name | category | socket | ramGen | formFactor | wattage | lengthMM | tier | basePrice`

### 2.1 CPUs

| id | brand | name | category | socket | ramGen | formFactor | wattage | lengthMM | tier | basePrice |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `CPU1` | `AMD` | `Ryzen 5 5600 (Tray)` | `CPU` | `AM4` | `DDR4` | `NONE` | `65` | `0` | `1` | `30500` |
| `CPU2` | `AMD` | `Ryzen 5 5600X (Tray)` | `CPU` | `AM4` | `DDR4` | `NONE` | `65` | `0` | `1` | `33000` |
| `CPU3` | `AMD` | `Ryzen 5 7500F (Tray)` | `CPU` | `AM5` | `DDR5` | `NONE` | `65` | `0` | `1` | `32999` |
| `CPU4` | `AMD` | `Ryzen 7 7700 (Tray)` | `CPU` | `AM5` | `DDR5` | `NONE` | `65` | `0` | `2` | `52400` |
| `CPU5` | `AMD` | `Ryzen 7 7800X3D (Tray)` | `CPU` | `AM5` | `DDR5` | `NONE` | `120` | `0` | `2` | `82900` |
| `CPU6` | `AMD` | `Ryzen 7 9800X3D` | `CPU` | `AM5` | `DDR5` | `NONE` | `120` | `0` | `3` | `115900` |
| `CPU7` | `AMD` | `Ryzen 9 9950X (Tray)` | `CPU` | `AM5` | `DDR5` | `NONE` | `170` | `0` | `3` | `149999` |
| `CPU8` | `AMD` | `Ryzen 9 9950X3D` | `CPU` | `AM5` | `DDR5` | `NONE` | `170` | `0` | `3` | `164900` |
| `CPU9` | `AMD` | `Ryzen 9 9950X3D2 Dual Edition` | `CPU` | `AM5` | `DDR5` | `NONE` | `200` | `0` | `3` | `290000` |

### 2.2 Motherboards

| id | brand | name | category | socket | ramGen | formFactor | wattage | lengthMM | tier | basePrice |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `MOBO1` | `Gigabyte` | `A520M K V2` | `Motherboard` | `AM4` | `DDR4` | `mATX` | `0` | `0` | `1` | `19500` |
| `MOBO2` | `Colorful` | `BATTLE-AX B450M-T M.2 V14` | `Motherboard` | `AM4` | `DDR4` | `mATX` | `0` | `0` | `1` | `21000` |
| `MOBO3` | `Gigabyte` | `B550M H ARGB` | `Motherboard` | `AM4` | `DDR4` | `mATX` | `0` | `0` | `1` | `27500` |
| `MOBO4` | `Gigabyte` | `A520M DS3H` | `Motherboard` | `AM4` | `DDR4` | `mATX` | `0` | `0` | `1` | `28990` |
| `MOBO5` | `Gigabyte` | `A620M H` | `Motherboard` | `AM5` | `DDR5` | `mATX` | `0` | `0` | `1` | `27500` |
| `MOBO6` | `ASUS` | `PRIME A620AM-K-CSM` | `Motherboard` | `AM5` | `DDR5` | `mATX` | `0` | `0` | `1` | `29499` |
| `MOBO7` | `ASUS` | `PRIME B850M-F-CSM` | `Motherboard` | `AM5` | `DDR5` | `mATX` | `0` | `0` | `2` | `42000` |
| `MOBO8` | `ASUS` | `TUF Gaming B850-PLUS WIFI` | `Motherboard` | `AM5` | `DDR5` | `ATX` | `0` | `0` | `2` | `88000` |
| `MOBO9` | `MSI` | `PRO X870E-S EVO WIFI` | `Motherboard` | `AM5` | `DDR5` | `ATX` | `0` | `0` | `3` | `89000` |
| `MOBO10` | `ASUS` | `X870 MAX GAMING WIFI7` | `Motherboard` | `AM5` | `DDR5` | `ATX` | `0` | `0` | `3` | `96800` |
| `MOBO11` | `MSI` | `MAG X870E TOMAHAWK MAX WIFI` | `Motherboard` | `AM5` | `DDR5` | `ATX` | `0` | `0` | `3` | `130000` |
| `MOBO12` | `Sapphire` | `NITRO+ X870EA PhantomLink` | `Motherboard` | `AM5` | `DDR5` | `ATX` | `0` | `0` | `3` | `130000` |
| `MOBO13` | `ASUS` | `ROG Crosshair X870E Dark Hero` | `Motherboard` | `AM5` | `DDR5` | `ATX` | `0` | `0` | `3` | `298000` |
| `MOBO14` | `Gigabyte` | `B760M H DDR4` | `Motherboard` | `LGA1700` | `DDR4` | `mATX` | `0` | `0` | `1` | `30500` |
| `MOBO15` | `ASUS` | `PRIME B760M-A DDR4` | `Motherboard` | `LGA1700` | `DDR4` | `mATX` | `0` | `0` | `2` | `38500` |
| `MOBO16` | `ASUS` | `B760M-AYW WIFI` | `Motherboard` | `LGA1700` | `DDR5` | `mATX` | `0` | `0` | `2` | `39000` |
| `MOBO17` | `Maxsun` | `B760M GAMING WIFI ACE-D5` | `Motherboard` | `LGA1700` | `DDR5` | `mATX` | `0` | `0` | `2` | `41799` |

### 2.3 RAM

| id | brand | name | category | socket | ramGen | formFactor | wattage | lengthMM | tier | basePrice |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `RAM1` | `Tracer` | `8GB (1x8GB) DDR4-3200 CL16` | `RAM` | `NONE` | `DDR4` | `NONE` | `0` | `0` | `1` | `14800` |
| `RAM2` | `ADATA` | `Premier 16GB DDR4-3200 C22` | `RAM` | `NONE` | `DDR4` | `NONE` | `0` | `0` | `1` | `33000` |
| `RAM3` | `Corsair` | `Vengeance LPX 32GB (2x16GB) DDR4-3200` | `RAM` | `NONE` | `DDR4` | `NONE` | `0` | `0` | `2` | `70000` |
| `RAM4` | `XPG` | `Spectrix D35G RGB 32GB (2x16GB) DDR4-3200 Black` | `RAM` | `NONE` | `DDR4` | `NONE` | `0` | `0` | `2` | `71999` |
| `RAM5` | `XPG` | `Spectrix D35G RGB 32GB (2x16GB) DDR4-3200 White` | `RAM` | `NONE` | `DDR4` | `NONE` | `0` | `0` | `2` | `71999` |
| `RAM6` | `Kingston` | `FURY Beast 16GB DDR5-6000` | `RAM` | `NONE` | `DDR5` | `NONE` | `0` | `0` | `1` | `80000` |
| `RAM7` | `Apacer` | `PANTHER RGB 32GB (2x16GB) DDR5-5600` | `RAM` | `NONE` | `DDR5` | `NONE` | `0` | `0` | `2` | `140000` |
| `RAM8` | `Apacer` | `NOX 32GB DDR5-6000 CL40` | `RAM` | `NONE` | `DDR5` | `NONE` | `0` | `0` | `2` | `150000` |
| `RAM9` | `Lexar` | `THOR 2nd Gen 32GB DDR5-6000 CL38` | `RAM` | `NONE` | `DDR5` | `NONE` | `0` | `0` | `2` | `170000` |
| `RAM10` | `G.Skill` | `Trident Z5 RGB 32GB DDR5-6000 CL36` | `RAM` | `NONE` | `DDR5` | `NONE` | `0` | `0` | `3` | `178500` |
| `RAM11` | `G.Skill` | `Trident Z5 Neo RGB 32GB DDR5-6000 CL36` | `RAM` | `NONE` | `DDR5` | `NONE` | `0` | `0` | `3` | `179000` |
| `RAM12` | `Lexar` | `ARES Gen2 RGB 32GB (2x16GB) DDR5-8000` | `RAM` | `NONE` | `DDR5` | `NONE` | `0` | `0` | `3` | `182000` |
| `RAM13` | `Corsair` | `Vengeance RGB 32GB (2x16GB) DDR5-6000 Black` | `RAM` | `NONE` | `DDR5` | `NONE` | `0` | `0` | `3` | `190000` |
| `RAM14` | `Corsair` | `Vengeance RGB 32GB (2x16GB) DDR5-6000 White` | `RAM` | `NONE` | `DDR5` | `NONE` | `0` | `0` | `3` | `255000` |
| `RAM15` | `Acer` | `Predator Hermes RGB 48GB DDR5-6000 CL28` | `RAM` | `NONE` | `DDR5` | `NONE` | `0` | `0` | `3` | `380000` |

### 2.4 GPUs

| id | brand | name | category | socket | ramGen | formFactor | wattage | lengthMM | tier | basePrice |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `GPU1` | `MSI` | `Ventus GeForce RTX 3050 6GB 2X OC` | `GPU` | `NONE` | `NONE` | `NONE` | `70` | `189` | `1` | `98000` |

### 2.5 Power Supplies

| id | brand | name | category | socket | ramGen | formFactor | wattage | lengthMM | tier | basePrice |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `PSU1` | `DeepCool` | `PF600X 600W 80+ Bronze` | `PSU` | `NONE` | `NONE` | `NONE` | `600` | `0` | `1` | `12500` |
| `PSU2` | `ID-Cooling` | `SE-650T 650W 80+ Bronze` | `PSU` | `NONE` | `NONE` | `NONE` | `650` | `0` | `1` | `13500` |
| `PSU3` | `ID-Cooling` | `SE-750T 750W 80+ Bronze` | `PSU` | `NONE` | `NONE` | `NONE` | `750` | `0` | `1` | `15000` |
| `PSU4` | `DeepCool` | `PF750D V2 750W 80+ Silver` | `PSU` | `NONE` | `NONE` | `NONE` | `750` | `0` | `2` | `16000` |
| `PSU5` | `Thermaltake` | `Smart BX3 Pro SE 750W 80+ Bronze` | `PSU` | `NONE` | `NONE` | `NONE` | `750` | `0` | `2` | `21799` |
| `PSU6` | `ID-Cooling` | `FG-750 750W 80+ Gold` | `PSU` | `NONE` | `NONE` | `NONE` | `750` | `0` | `2` | `22500` |
| `PSU7` | `ID-Cooling` | `FG-850 850W 80+ Gold` | `PSU` | `NONE` | `NONE` | `NONE` | `850` | `0` | `2` | `24500` |
| `PSU8` | `Lian Li` | `EDGE Gold V2 850W 80+ Gold Black` | `PSU` | `NONE` | `NONE` | `NONE` | `850` | `0` | `2` | `30000` |
| `PSU9` | `ID-Cooling` | `FG-1000 1000W 80+ Gold` | `PSU` | `NONE` | `NONE` | `NONE` | `1000` | `0` | `3` | `30000` |
| `PSU10` | `MSI` | `MAG A1000GLS 1000W 80+ Gold` | `PSU` | `NONE` | `NONE` | `NONE` | `1000` | `0` | `3` | `39999` |
| `PSU11` | `Corsair` | `HX1200i 1200W 80+ Platinum` | `PSU` | `NONE` | `NONE` | `NONE` | `1200` | `0` | `3` | `93500` |

### 2.6 PC Cases (`lengthMM` = max GPU clearance)

| id | brand | name | category | socket | ramGen | formFactor | wattage | lengthMM | tier | basePrice |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `CASE1` | `Thermaltake` | `Vision 330 CR ARGB Black` | `Case` | `NONE` | `NONE` | `ATX` | `0` | `420` | `2` | `22000` |
| `CASE2` | `Thermaltake` | `Vision 330 CR ARGB White` | `Case` | `NONE` | `NONE` | `ATX` | `0` | `420` | `2` | `22500` |
| `CASE3` | `Lian Li` | `B4-mATX Compact Black` | `Case` | `NONE` | `NONE` | `mATX` | `0` | `358` | `2` | `22500` |
| `CASE4` | `Lian Li` | `B4-mATX Compact White` | `Case` | `NONE` | `NONE` | `mATX` | `0` | `358` | `2` | `23500` |

---

## 3. Retailer Offers (`data/offers.bin`)

| productID | retailer | url | pricePKR | inStock | lastChecked |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `CPU1` | `TEKZONE` | `https://www.tekzone.pk/products/amd-ryzen-5-5600` | `30500` | `true` | `2026-12-25` |
| `CPU2` | `TEKZONE` | `https://www.tekzone.pk/products/amd-ryzen-5-5600x` | `33000` | `true` | `2026-12-25` |
| `CPU2` | `ZahComputers` | `https://zahcomputers.pk/product/amd-ryzen-5-5600x-processor-6c-12t-35mb-cache-up-to-4-6-ghz-max-boost-tray/` | `35999` | `true` | `2026-12-25` |
| `CPU3` | `ZahComputers` | `https://zahcomputers.pk/product/amd-ryzen-5-7500f-zen-4-cpu-processor-tray` | `32999` | `true` | `2026-12-24` |
| `CPU3` | `TEKZONE` | `https://www.tekzone.pk/products/amd-ryzen-5-7500f` | `33400` | `true` | `2026-12-25` |
| `CPU4` | `TEKZONE` | `https://www.tekzone.pk/products/amd-ryzen-7-7700` | `52400` | `true` | `2026-12-25` |
| `CPU4` | `ZahComputers` | `https://zahcomputers.pk/product/amd-ryzen-7-7700-3-8-ghz-eight-core-am5-processorr-tray` | `54500` | `true` | `2026-12-24` |
| `CPU5` | `TEKZONE` | `https://www.tekzone.pk/products/amd-ryzen-7-7800x3d` | `82900` | `true` | `2026-12-25` |
| `CPU5` | `ZahComputers` | `https://zahcomputers.pk/product/amd-ryzen-7-7800x3d-8-core-16-thread-gaming-desktop-processor-tray` | `87999` | `true` | `2026-12-24` |
| `CPU6` | `TEKZONE` | `https://www.tekzone.pk/products/amd-ryzen-7-9800x3d` | `115900` | `true` | `2026-12-25` |
| `CPU6` | `ZahComputers` | `https://zahcomputers.pk/product/amd-ryzen-7-9800x3d-4-7-ghz-eight-core-am5-processor` | `132000` | `true` | `2026-12-24` |
| `CPU7` | `ZahComputers` | `https://zahcomputers.pk/product/amd-ryzen-9-9950x-4-3-ghz-16-core-am5-gaming-processor-tray` | `149999` | `true` | `2026-12-24` |
| `CPU8` | `TEKZONE` | `https://www.tekzone.pk/products/amd-ryzen-9-9950x3d` | `164900` | `true` | `2026-12-25` |
| `CPU8` | `ZahComputers` | `https://zahcomputers.pk/product/amd-ryzen-9-9950x3d-4-4-ghz-16-core-am5-gaming-processor` | `190000` | `true` | `2026-12-24` |
| `CPU9` | `ZahComputers` | `https://zahcomputers.pk/product/amd-ryzen-9-9950x3d2-dual-edition-16-core-32-thread-desktop-processor` | `290000` | `true` | `2026-12-24` |
| `MOBO1` | `TEKZONE` | `https://www.tekzone.pk/products/gigabyte-a520m-k-v2` | `19500` | `true` | `2026-12-25` |
| `MOBO2` | `ZahComputers` | `https://zahcomputers.pk/product/colorful-battle-ax-b450m-t-m-2-v14-amd-b450-micro-atx-motherboard` | `21000` | `true` | `2026-12-22` |
| `MOBO3` | `TEKZONE` | `https://www.tekzone.pk/products/gigabyte-b550m-h-argb` | `27500` | `true` | `2026-12-25` |
| `MOBO4` | `ZahComputers` | `https://zahcomputers.pk/product/gigabyte-a520m-ds3h-amd-am4-microatx-motherboard` | `28990` | `true` | `2026-12-22` |
| `MOBO5` | `TEKZONE` | `https://www.tekzone.pk/products/gigabyte-a620m-h` | `27500` | `true` | `2026-12-25` |
| `MOBO6` | `ZahComputers` | `https://zahcomputers.pk/product/asus-prime-a620am-k-csm-micro-atx-motherboard` | `29499` | `true` | `2026-12-22` |
| `MOBO7` | `ZahComputers` | `https://zahcomputers.pk/product/asus-prime-b850m-f-csm-micro-atx-motherboard` | `42000` | `true` | `2026-12-22` |
| `MOBO8` | `ZahComputers` | `https://zahcomputers.pk/product/asus-tuf-gaming-b850-plus-wifi-amd-atx-motherboard` | `88000` | `true` | `2026-12-22` |
| `MOBO9` | `ZahComputers` | `https://zahcomputers.pk/product/msi-pro-x870e-s-evo-wifi-amd-x870e-am5-atx-motherboard` | `89000` | `true` | `2026-12-22` |
| `MOBO10` | `ZahComputers` | `https://zahcomputers.pk/product/asus-x870-max-gaming-wifi7-w-am5-atx-motherboard-amd-x870-chipset-4x-ddr5-dimm-slots-up-to-256gb-max-memory-1x-pcie-5-0-x16-3x-m-2-slots-wi-fi-7-bluetooth-v5-4` | `96800` | `true` | `2026-12-22` |
| `MOBO11` | `ZahComputers` | `https://zahcomputers.pk/product/msi-mag-x870e-tomahawk-max-wifi-amd-am5-atx-motherboard` | `130000` | `true` | `2026-12-22` |
| `MOBO12` | `ZahComputers` | `https://zahcomputers.pk/product/sapphire-nitro-x870ea-phantomlink-edition` | `130000` | `true` | `2026-12-22` |
| `MOBO13` | `ZahComputers` | `https://zahcomputers.pk/product/asus-rog-crosshair-x870e-dark-hero-atx-gaming-motherboard` | `298000` | `true` | `2026-12-22` |
| `MOBO14` | `TEKZONE` | `https://www.tekzone.pk/products/gigabyte-b760m-h-ddr4` | `30500` | `true` | `2026-12-25` |
| `MOBO15` | `ZahComputers` | `https://zahcomputers.pk/product/asus-prime-b760m-a-ddr4-lga-1700-micro-atx-motherboard` | `38500` | `true` | `2026-12-22` |
| `MOBO16` | `ZahComputers` | `https://zahcomputers.pk/product/asus-b760m-ayw-wifi-micro-atx-motherboard` | `39000` | `true` | `2026-12-22` |
| `MOBO17` | `ZahComputers` | `https://zahcomputers.pk/product/maxsun-b760m-gaming-wifi-ace-d5-ddr5-intel-micro-atx-motherboard` | `41799` | `true` | `2026-12-22` |
| `RAM1` | `TEKZONE` | `https://www.tekzone.pk/products/tracer-ddr4-8gb-3200mhz-cl16` | `14800` | `true` | `2026-12-25` |
| `RAM2` | `ZahComputers` | `https://zahcomputers.pk/product/adata-premier-16gb-3200mhz-c22-ddr4-u-dimm-memory` | `33000` | `true` | `2026-12-25` |
| `RAM3` | `ZahComputers` | `https://zahcomputers.pk/product/corsair-vengeance-lpx-32gb-2-x-16gb-288-pin-ddr4-sdram-ddr4-3200mhz-desktop-memory` | `70000` | `true` | `2026-12-25` |
| `RAM4` | `ZahComputers` | `https://zahcomputers.pk/product/xpg-spectrix-d35g-rgb-32gb-2x16gb-3200mhz-cl16-ddr4-dram-desktop-memory-black` | `71999` | `true` | `2026-12-25` |
| `RAM5` | `ZahComputers` | `https://zahcomputers.pk/product/xpg-spectrix-d35g-rgb-32gb-2x16gb-3200mhz-cl16-ddr4-dram-desktop-memory-white` | `71999` | `true` | `2026-12-25` |
| `RAM6` | `ZahComputers` | `https://zahcomputers.pk/product/kingston-fury-beast-16gb-288-pin-pc-ram-ddr5-6000-desktop-memory-copy` | `80000` | `true` | `2026-12-25` |
| `RAM7` | `ZahComputers` | `https://zahcomputers.pk/product/apacer-panther-rgb-ddr5-32gb-2-16gb-5600mhz-desktop-gaming-ram` | `140000` | `true` | `2026-12-25` |
| `RAM8` | `ZahComputers` | `https://zahcomputers.pk/product/apacer-nox-ddr5-32gb-6000mhz-cl40-desktop-gaming-ram` | `150000` | `true` | `2026-12-25` |
| `RAM9` | `TEKZONE` | `https://www.tekzone.pk/products/lexar-thor-2nd-gen-ddr5-6000-cl38` | `170000` | `true` | `2026-12-25` |
| `RAM10` | `TEKZONE` | `https://www.tekzone.pk/products/g-skill-trident-z5-rgb-ddr5-6000-cl36` | `178500` | `true` | `2026-12-25` |
| `RAM11` | `TEKZONE` | `https://www.tekzone.pk/products/g-skill-trident-z5-neo-rgb-ddr5-6000-cl36` | `179000` | `true` | `2026-12-25` |
| `RAM12` | `ZahComputers` | `https://zahcomputers.pk/product/lexar-ares-gen2-rgb-ddr5-32gb-kit-2-x-16gb-8000mhz-desktop-memory-cl38-intel-xmp-3-0-rgb-1-45v` | `182000` | `true` | `2026-12-25` |
| `RAM13` | `ZahComputers` | `https://zahcomputers.pk/product/corsair-vengeance-rgb-32gb-ddr5-6000mhz-ram-kit-2-16gb-blk` | `190000` | `true` | `2026-12-25` |
| `RAM14` | `ZahComputers` | `https://zahcomputers.pk/product/corsair-vengeance-rgb-32gb-ddr5-6000mhz-ram-kit-2-16gb` | `255000` | `true` | `2026-12-25` |
| `RAM15` | `TEKZONE` | `https://www.tekzone.pk/products/acer-predator-hermes-rgb-ddr5-6000-cl28` | `380000` | `true` | `2026-12-25` |
| `GPU1` | `ZahComputers` | `https://zahcomputers.pk/product/msi-ventus-geforce-rtx-3050-6gb-2x-oc-gddr6-pci-express-4-0-x8-atx-graphics-cards` | `98000` | `true` | `2026-12-24` |
| `PSU1` | `ZahComputers` | `https://zahcomputers.pk/product/deepcool-pf600x-600w-80-plus-bronze-power-supply` | `12500` | `true` | `2026-12-24` |
| `PSU2` | `ZahComputers` | `https://zahcomputers.pk/product/id-cooling-se-650t-650w-80-plus-bronze-power-supply` | `13500` | `true` | `2026-12-24` |
| `PSU3` | `ZahComputers` | `https://zahcomputers.pk/product/id-cooling-se-750t-750w-80-plus-bronze-power-supply` | `15000` | `true` | `2026-12-24` |
| `PSU4` | `ZahComputers` | `https://zahcomputers.pk/product/deepcool-pf750d-v2-750w-80-plus-silver-power-supply` | `16000` | `true` | `2026-12-24` |
| `PSU5` | `ZahComputers` | `https://zahcomputers.pk/product/thermaltake-smart-bx3-pro-se-750w-power-supply` | `21799` | `true` | `2026-12-24` |
| `PSU6` | `ZahComputers` | `https://zahcomputers.pk/product/id-cooling-fg-750-750w-80-plus-gold-fully-modular-power-supply` | `22500` | `true` | `2026-12-24` |
| `PSU7` | `ZahComputers` | `https://zahcomputers.pk/product/id-cooling-fg-850-850w-80-plus-gold-fully-modular-power-supply` | `24500` | `true` | `2026-12-24` |
| `PSU8` | `ZahComputers` | `https://zahcomputers.pk/product/lian-li-edge-gold-v2-850w-80-plus-gold-fully-modular-atx-3-1-power-supply-black` | `30000` | `true` | `2026-12-24` |
| `PSU9` | `ZahComputers` | `https://zahcomputers.pk/product/id-cooling-fg-1000-1000w-80-plus-gold-fully-modular-power-supply` | `30000` | `true` | `2026-12-24` |
| `PSU10` | `ZahComputers` | `https://zahcomputers.pk/product/msi-mag-a1000gls-pcie5-1000w-80-plus-gold-fully-modular-power-supply` | `39999` | `true` | `2026-12-24` |
| `PSU11` | `ZahComputers` | `https://zahcomputers.pk/product/corsair-hx1200i-1200w-80-plus-platinum-fully-modular-power-supply` | `93500` | `true` | `2026-12-24` |
| `CASE1` | `ZahComputers` | `https://zahcomputers.pk/product/thermaltake-vision-330-cr-argb-mid-tower-gaming-pc-case-black` | `22000` | `true` | `2026-12-24` |
| `CASE2` | `ZahComputers` | `https://zahcomputers.pk/product/thermaltake-vision-330-cr-argb-mid-tower-gaming-pc-case-white` | `22500` | `true` | `2026-12-24` |
| `CASE3` | `ZahComputers` | `https://zahcomputers.pk/product/lian-li-b4-matx-compact-black-pc-case` | `22500` | `true` | `2026-12-25` |
| `CASE4` | `ZahComputers` | `https://zahcomputers.pk/product/lian-li-b4-matx-compact-white-pc-case` | `23500` | `true` | `2026-12-24` |

---

## 4. Price History (`data/prices.bin`)

One verified baseline snapshot per product (`YYYY-MM-DD`).

| productID | pricePKR | date |
| :--- | :--- | :--- |
| `CPU1` | `30500` | `2026-12-25` |
| `CPU2` | `33000` | `2026-12-25` |
| `CPU3` | `32999` | `2026-12-24` |
| `CPU4` | `52400` | `2026-12-25` |
| `CPU5` | `82900` | `2026-12-25` |
| `CPU6` | `115900` | `2026-12-25` |
| `CPU7` | `149999` | `2026-12-24` |
| `CPU8` | `164900` | `2026-12-25` |
| `CPU9` | `290000` | `2026-12-24` |
| `MOBO1` | `19500` | `2026-12-25` |
| `MOBO2` | `21000` | `2026-12-22` |
| `MOBO3` | `27500` | `2026-12-25` |
| `MOBO4` | `28990` | `2026-12-22` |
| `MOBO5` | `27500` | `2026-12-25` |
| `MOBO6` | `29499` | `2026-12-22` |
| `MOBO7` | `42000` | `2026-12-22` |
| `MOBO8` | `88000` | `2026-12-22` |
| `MOBO9` | `89000` | `2026-12-22` |
| `MOBO10` | `96800` | `2026-12-22` |
| `MOBO11` | `130000` | `2026-12-22` |
| `MOBO12` | `130000` | `2026-12-22` |
| `MOBO13` | `298000` | `2026-12-22` |
| `MOBO14` | `30500` | `2026-12-25` |
| `MOBO15` | `38500` | `2026-12-22` |
| `MOBO16` | `39000` | `2026-12-22` |
| `MOBO17` | `41799` | `2026-12-22` |
| `RAM1` | `14800` | `2026-12-25` |
| `RAM2` | `33000` | `2026-12-25` |
| `RAM3` | `70000` | `2026-12-25` |
| `RAM4` | `71999` | `2026-12-25` |
| `RAM5` | `71999` | `2026-12-25` |
| `RAM6` | `80000` | `2026-12-25` |
| `RAM7` | `140000` | `2026-12-25` |
| `RAM8` | `150000` | `2026-12-25` |
| `RAM9` | `170000` | `2026-12-25` |
| `RAM10` | `178500` | `2026-12-25` |
| `RAM11` | `179000` | `2026-12-25` |
| `RAM12` | `182000` | `2026-12-25` |
| `RAM13` | `190000` | `2026-12-25` |
| `RAM14` | `255000` | `2026-12-25` |
| `RAM15` | `380000` | `2026-12-25` |
| `GPU1` | `98000` | `2026-12-24` |
| `PSU1` | `12500` | `2026-12-24` |
| `PSU2` | `13500` | `2026-12-24` |
| `PSU3` | `15000` | `2026-12-24` |
| `PSU4` | `16000` | `2026-12-24` |
| `PSU5` | `21799` | `2026-12-24` |
| `PSU6` | `22500` | `2026-12-24` |
| `PSU7` | `24500` | `2026-12-24` |
| `PSU8` | `30000` | `2026-12-24` |
| `PSU9` | `30000` | `2026-12-24` |
| `PSU10` | `39999` | `2026-12-24` |
| `PSU11` | `93500` | `2026-12-24` |
| `CASE1` | `22000` | `2026-12-24` |
| `CASE2` | `22500` | `2026-12-24` |
| `CASE3` | `22500` | `2026-12-25` |
| `CASE4` | `23500` | `2026-12-24` |

---

## 5. Saved Builds (`data/builds.bin`) & Shares (`data/shares.bin`)

All builds are verified for socket, RAM generation, board/case form factor, GPU clearance, and PSU wattage.

### 5.1 Saved Builds (`data/builds.bin`)

| buildID | ownerUsername | buildName | cpuID | moboID | ramID | gpuID | psuID | caseID | totalPKR |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| `B101` | `hamza_gamer` | `Budget 1080p Gaming (AM4)` | `CPU1` | `MOBO3` | `RAM3` | `GPU1` | `PSU1` | `CASE1` | `260500` |
| `B102` | `ali_dev` | `Dev + Light Gaming (AM5 DDR5)` | `CPU4` | `MOBO7` | `RAM7` | `GPU1` | `PSU2` | `CASE1` | `367900` |

### 5.2 Shared Builds (`data/shares.bin`)

| buildID | sender | recipient |
| :--- | :--- | :--- |
| `B102` | `ali_dev` | `hamza_gamer` |

---

## 6. Default Admin Config (`data/config.bin`)

| key | value | type |
| :--- | :--- | :--- |
| `SEARCH_LIMIT_X` | `20` | `int` |
| `WINDOW_Y_MINUTES` | `10` | `int` |
| `MAX_RETAILER_SOURCES` | `5` | `int` |
| `MAX_RESULTS_PER_SEARCH` | `40` | `int` |
| `MAX_SAVED_BUILDS` | `20` | `int` |
| `PRICE_REFRESH_MINUTES` | `30` | `int` |
| `RETAILER_FETCHES_PER_MIN` | `10` | `int` |
| `MAX_PENDING_JOBS` | `300` | `int` |
| `PRICE_HISTORY_DAYS` | `180` | `int` |
| `APP_LOCKED` | `false` | `bool` |