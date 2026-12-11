# File Cetak 3D Sasis & Bracket Motor (Kelompok 13)

Seluruh file `.stl` di folder ini sudah diverifikasi *watertight* (`open_edges = 0`) dan mengikuti batas ukuran wajib spesifikasi robot (lebar total termasuk roda ~17,4 cm <= 20 cm, tinggi total termasuk baterai ~19,5 cm <= 30 cm).

## Daftar File & Jumlah Cetak

| File STL | Jumlah Cetak | Ukuran Fisik | Fungsi |
| :--- | :---: | :---: | :--- |
| `base_deck.stl` | **1x** | 126 x 80 x 4.0 mm | Pelat lantai bawah: dudukan slot M3 motor `JGA25-370` & dudukan `MPU6050` tepat di atas garis poros roda. |
| `middle_pcb_deck.stl` | **1x** | 126 x 80 x 3.6 mm | Pelat lantai tengah: dudukan perfboard `7x9 cm` atau `5x7 cm` serta lubang jalur kabel samping. |
| `top_battery_deck.stl` | **1x** | 126 x 80 x 3.6 mm | Pelat lantai atas: 4 slot tali *Velcro* baterai LiPo 3S & lubang *snap-in* saklar *rocker* `KCD11` (19 x 13 mm). |
| `jga25_motor_bracket.stl` | **2x** *(opsional)* | 28 x 30 x 32 mm | Bracket L bersirip penguat untuk motor `JGA25-370` (diameter 25 mm). Cetak jika tidak memakai bracket besi 25 mm pabrikan. |

## Setelan Slicer untuk Printer Lab B401 (Cura / OrcaSlicer / Bambu Studio)

- **Material:** PLA+ atau PETG
- **Layer Height:** `0.20 mm` (atau `0.24 mm` Draft agar lebih cepat selesai di antrian lab)
- **Wall Loops / Perimeters:** `4` dinding (khusus `jga25_motor_bracket.stl` wajib 4 dinding agar dudukan motor kaku)
- **Infill:** `25% - 30%` Grid / Gyroid (`40%` untuk `jga25_motor_bracket.stl`)
- **Support:** **OFF (Tanpa Support)** untuk semua pelat deck; untuk `jga25_motor_bracket.stl` putar rebah pada salah satu sisi luar sirip atau cetak tegak dengan *support* minimal pada lubang tengah 7,6 mm.
- **Estimasi Waktu Cetak Gabungan:** ~1,5 - 2 jam pada printer CoreXY (Bambu/Creality K1) atau ~2,5 - 3 jam pada Ender-3 standar.
