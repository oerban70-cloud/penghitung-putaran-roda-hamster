# Penghitung Putaran Roda Hamster — ESP32 + Sensor Hall A3144 + LCD I2C

Hamster lari semalam, berapa putaran rodanya? Satu magnet kecil ditempel
di roda hamster. Tiap magnet melewati sensor Hall A3144, ESP32 menambah
hitungan satu putaran lewat interrupt. LCD menampilkan jumlah putaran,
jarak tempuh, dan kecepatan sesaat. Pagi hari tinggal baca angkanya.

Video: https://youtube.com/shorts/pVtA_FoBe5M
Video tutorial lengkap: https://www.youtube.com/watch?v=zcPOR0DVveU

## Cara kerja

- Satu magnet di roda = satu pulsa per putaran. Output A3144 aktif LOW
  memicu interrupt FALLING di GPIO27, jadi putaran cepat tidak terlewat.
- Pulsa ganda di bawah 30 ms ditolak, supaya satu magnet tidak terhitung
  dua kali.
- Jarak dihitung dari keliling roda. Roda diameter 20 cm kelilingnya
  pi x 20 = 62,8 cm per putaran, jadi 1000 putaran = 628 meter.
- Kecepatan sesaat dari selang putaran terakhir. Contoh 2 putaran per
  detik = 1,26 meter per detik = 4,5 km/jam. Roda berhenti lebih dari
  3 detik, kecepatan ditampilkan nol.
- Buzzer berbunyi pendek tiap kelipatan 1000 putaran.
- Tombol menolkan hitungan, misalnya pagi hari sebelum malam berikutnya.

## Komponen

| Komponen | Keterangan |
|---|---|
| ESP32 DevKit | otak penghitung |
| Sensor Hall A3144 | unipolar, aktif LOW, suplai 4,5-24 V |
| Magnet kecil | satu, ditempel di roda hamster |
| Resistor 10k | pull-up output A3144 ke 3V3 |
| LCD 16x2 I2C | alamat umumnya 0x27 |
| Buzzer pasif | bip tiap 1000 putaran |
| Tombol tekan | nolkan hitungan |
| Adaptor USB 5V | catu daya alat |

## Wiring

| Dari | Ke |
|---|---|
| A3144 VCC | 5V (VIN ESP32) |
| A3144 GND | GND bersama |
| A3144 OUT | ESP32 GPIO27 |
| Resistor 10k | dari A3144 OUT ke 3V3 ESP32 |
| LCD I2C SDA | ESP32 GPIO21 |
| LCD I2C SCL | ESP32 GPIO22 |
| LCD I2C VCC | 5V (VIN) |
| LCD I2C GND | GND bersama |
| Buzzer pasif + | ESP32 GPIO25 |
| Buzzer pasif - | GND bersama |
| Tombol kaki 1 | ESP32 GPIO32 (pull-up internal) |
| Tombol kaki 2 | GND bersama |
| Adaptor USB 5V | VIN dan GND ESP32 |

Skema lengkap ada di `schematic.png`.

Penting soal suplai sensor: A3144 butuh suplai 4,5-24 V, jadi VCC-nya
dari 5V, bukan 3V3. Output-nya open-collector, hanya bisa menarik ke
GND, jadi resistor pull-up 10k dipasang dari OUT ke 3V3. Dengan begitu
GPIO27 hanya pernah melihat 3,3V, tidak pernah 5V. Arus pull-up saat
sensor aktif hanya 3,3V dibagi 10k = 0,33 mA, jauh di bawah batas
sink output A3144 sebesar 25 mA.

Magnet tidak terdeteksi? A3144 unipolar, hanya bereaksi pada satu
kutub (kutub selatan menghadap muka bertanda sensor). Balik magnetnya.
Jarak magnet ke sensor sekitar 5-10 mm, dan pastikan magnet tidak
menyentuh sensor saat roda berputar.

## Konfigurasi

Semua pengaturan ada di bagian atas sketch
`PenghitungPutaranRodaHamster/PenghitungPutaranRodaHamster.ino`:

```cpp
constexpr float DIAMETER_RODA_CM = 20.0f;       // ukur roda hamstermu
constexpr unsigned long JARAK_MINIMUM_MS = 30;  // tolak pulsa ganda
constexpr unsigned long KELIPATAN_BIP = 1000;   // bip tiap 1000 putaran
```

Ukur diameter roda hamstermu dan ubah `DIAMETER_RODA_CM` supaya jarak
tempuhnya akurat.

## Library

- LiquidCrystal_I2C 1.1.2 (ZIP ada di folder `libraries/`)

## Verifikasi compile

Sketch terverifikasi compile 16 Des 2026 dengan arduino-cli 1.6.0,
ESP32 core 4.0.0: sketch 328.787 byte (25%), RAM global 25.324 byte
(7%). Catatan jujur: ini desain dan kode yang terverifikasi compile,
belum dites fisik sebagai satu alat jadi.

## Lisensi

MIT, lihat `LICENSE`.
