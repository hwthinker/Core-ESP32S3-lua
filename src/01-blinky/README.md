# 01 - Blinky

Menyalakan dan mematikan dua LED onboard secara bergantian, lalu mengirim statusnya ke Serial Monitor.

| LED  | GPIO |
|------|------|
| LED1 | 10   |
| LED2 | 11   |

Urutannya: LED1 ON → LED1 OFF → LED2 ON → LED2 OFF, masing-masing 1 detik.

## Cara pakai (PlatformIO)

Jalankan dari folder root repo:

```bash
# build + upload (env ini adalah default_envs, jadi -e boleh tidak ditulis)
pio run -e 01-blinky -t upload

# buka Serial Monitor (115200 baud)
pio device monitor -e 01-blinky
```

Di VS Code, pilih env `env:01-blinky` di status bar PlatformIO, lalu klik **Upload** dan **Monitor**.

Keluaran di Serial Monitor:

```
LED1 ON
LED1 OFF
LED2 ON
LED2 OFF
```

## Cara pakai (Arduino IDE)

1. Buat sketch baru, lalu salin isi `main.cpp` ke dalamnya. Baris `#include <Arduino.h>` boleh dihapus.
2. Pilih board **ESP32S3 Dev Module**. Cara instalnya ada di [README utama](../../README.md).
3. Atur **USB CDC On Boot** sesuai posisi switch USB (lihat README utama):
   - Switch di **Serial USB (CH343)** → USB CDC On Boot: **Disabled**
   - Switch di **Native USB** → USB CDC On Boot: **Enabled**
4. Klik Upload, lalu buka Serial Monitor dengan baud **115200**.

## Catatan

- Env ini mengaktifkan PSRAM octal (`-DBOARD_HAS_PSRAM`, `qio_opi`). Tidak masalah karena contoh ini tidak memakai GPIO33–37.
  Kalau modul kamera terpasang di J2, log boot akan menampilkan `PSRAM ID read error` dan PSRAM tidak terbaca. LED tetap jalan.
  Lihat [02-camera-test](../02-camera-test/README.md#bukti-kamera-terpasang-membuat-psram-gagal).
- Kalau upload macet di `Connecting....`: tahan tombol **BOOT**, tekan dan lepas **RST**, lepas **BOOT**, lalu upload lagi.
