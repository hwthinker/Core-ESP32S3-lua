# 02 - Camera Test (OV2640)

Uji modul kamera **OV2640 24-pin** (jenis yang dipakai ESP32-CAM) di konektor FPC **J2** board Core-ESP32S3.
Sketch ini:

- mendeteksi sensor lewat SCCB/I2C dan mencetak PID-nya (OV2640 = `0x26`)
- mengambil frame terus-menerus lalu mencetak FPS dan ukuran JPEG tiap 3 detik
- bisa mengirim satu foto lewat serial dalam bentuk base64
- membuat WiFi AP dengan halaman web untuk melihat gambar kamera

## ⚠️ PSRAM harus dimatikan

Board ini memakai chip **ESP32-S3 N16R8** (flash 16MB, PSRAM 8MB octal *di dalam chip*).
PSRAM octal memakai **GPIO33–37**, dan lima jalur kamera juga lewat pin yang sama:

| Sinyal kamera | GPIO | Keterangan          |
|---------------|------|---------------------|
| XCLK          | 39   |                     |
| SIOD (SDA)    | 21   |                     |
| SIOC (SCL)    | 46   |                     |
| Y9 / D7       | 40   |                     |
| Y8 / D6       | 38   |                     |
| Y7 / D5       | 37   | bentrok PSRAM       |
| Y6 / D4       | 35   | bentrok PSRAM       |
| Y5 / D3       | 33   | bentrok PSRAM       |
| Y4 / D2       | 48   |                     |
| Y3 / D1       | 47   |                     |
| Y2 / D0       | 34   | bentrok PSRAM       |
| VSYNC         | 42   |                     |
| HREF          | 41   |                     |
| PCLK          | 36   | bentrok PSRAM       |
| PWDN / RESET  | -1   | tidak tersambung    |

Karena itu env `02-camera-test` **tidak** memakai `-DBOARD_HAS_PSRAM`, dan `memory_type`-nya `qio_qspi`.
Frame buffer ditaruh di RAM internal (`CAMERA_FB_IN_DRAM`, `fb_count = 1`), jadi resolusi maksimal sekitar **SVGA 800x600**.
UXGA atau aplikasi AI yang butuh buffer besar tidak akan muat.

> Jangan pakai pinout `CAMERA_MODEL_ESP32S3_EYE` atau model bawaan contoh CameraWebServer. Pinout-nya berbeda.

Untuk mengecek varian chip board kamu:

```bash
python3 ~/.platformio/packages/tool-esptoolpy/esptool.py --port /dev/ttyACM0 flash_id
# Features: WiFi, BLE, Embedded PSRAM 8MB ...  → varian R8, PSRAM wajib dimatikan
```

## Pemasangan kamera

Matikan board dulu. Cocokkan **pin 1** dan **sisi kontak** kabel FPC dengan konektor J2, lalu kunci flip-lock-nya.
Kalau terbalik, sensor tidak terdeteksi dan bisa rusak.

## Cara pakai (PlatformIO)

Jalankan dari folder root repo:

```bash
pio run -e 02-camera-test -t upload
pio device monitor -e 02-camera-test        # 115200 baud
```

Di VS Code, pilih env `env:02-camera-test` di status bar PlatformIO, lalu klik **Upload** dan **Monitor**.

Contoh keluaran (sudah diuji di board N16R8):

```
=== Core-ESP32S3 camera test ===
Chip: ESP32-S3 rev 0, flash 16 MB
PSRAM terdeteksi: 0 bytes (harus 0 = PSRAM dimatikan)
[CAM] Sensor PID=0x26 VER=0x42 MIDH=0x7f MIDL=0xa2
[CAM] Terdeteksi: OV2640
[WIFI] AP 'CoreS3-CAM-Test' aktif, buka http://192.168.4.1
[STAT] 25.0 fps, rata2 3184 bytes/frame, heap 240764
```

### Perintah lewat Serial Monitor

Ketik satu karakter lalu tekan Enter:

| Perintah | Fungsi                                                             |
|----------|--------------------------------------------------------------------|
| `1`      | Resolusi QVGA 320x240                                              |
| `2`      | Resolusi VGA 640x480                                               |
| `3`      | Resolusi SVGA 800x600                                              |
| `c`      | Ambil 1 foto, dikirim sebagai base64 di antara `---JPEG-BEGIN---` dan `---JPEG-END---` |

### Menyimpan foto ke file `.jpg`

**Cara mudah (disarankan):** pakai skrip `capture.py`. Skrip ini mengirim `c`, menangkap base64-nya, lalu langsung menyimpannya jadi JPEG.
Tutup dulu `pio device monitor` karena port serial tidak bisa dipakai dua program sekaligus.

```bash
python3 src/02-camera-test/capture.py                    # -> foto.jpg (QVGA)
python3 src/02-camera-test/capture.py -r 2 -o vga.jpg    # ganti ke VGA dulu, lalu foto
python3 src/02-camera-test/capture.py -p COM5            # Windows
```

Skrip ini butuh `pyserial` (`pip install pyserial`). Bisa juga pakai python bawaan PlatformIO: `~/.platformio/penv/bin/python src/02-camera-test/capture.py`.

**Cara manual:** salin keluaran Serial Monitor ke `foto.txt`, lalu buang baris penanda `---JPEG-BEGIN--- ...` dan `---JPEG-END---` sebelum di-decode.
Baris penanda bukan base64, jadi kalau ikut di-decode muncul `base64: error: invalid input`.

```bash
grep -v -- '---JPEG' foto.txt | base64 -d > foto.jpg
```

### Melihat gambar lewat browser

1. Sambungkan HP atau laptop ke WiFi **`CoreS3-CAM-Test`** dengan password **`camtest123`**.
2. Buka **http://192.168.4.1**. Gambar diperbarui tiap 0,5 detik.
3. Untuk satu foto saja, buka **http://192.168.4.1/capture**.

## Cara pakai (Arduino IDE)

1. Buat sketch baru, lalu salin isi `main.cpp` ke dalamnya.
2. Pilih board **ESP32S3 Dev Module**, lalu atur menu Tools:
   - **PSRAM: Disabled**  ← wajib
   - **Flash Size: 16MB (128Mb)**
   - **Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS)** atau partisi lain yang muat
   - **USB CDC On Boot** sesuai posisi switch USB (Disabled untuk CH343, Enabled untuk Native USB)
3. Upload, lalu buka Serial Monitor dengan baud **115200**.

## Hasil uji

| Resolusi        | FPS (tanpa WiFi client) | Ukuran JPEG |
|-----------------|-------------------------|-------------|
| QVGA 320x240    | ~25 fps                 | ~3 KB       |
| VGA 640x480     | ~12,5 fps               | ~9 KB       |
| SVGA 800x600    | ~12 fps                 | ~14 KB      |

## Troubleshooting

- **`esp_camera_init GAGAL: 0x20001` (ESP_ERR_CAMERA_NOT_DETECTED)**: sensor tidak terdeteksi. Cek arah kabel FPC dan pastikan flip-lock terkunci.
- **Gambar bergaris atau acak**: PSRAM masih aktif. Cek baris `PSRAM terdeteksi`, nilainya harus 0.
- **`[STAT] tidak ada frame!`**: resolusi terlalu besar untuk DRAM. Kembali ke `1` (QVGA).
- **Gambar gelap**: wajar beberapa detik setelah boot karena auto-exposure sedang menyesuaikan. Arahkan juga kamera ke tempat yang terang.
