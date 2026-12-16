/*
 * Video YouTube (Short): https://youtube.com/shorts/pVtA_FoBe5M
 * Video tutorial lengkap: https://www.youtube.com/watch?v=zcPOR0DVveU
 * Channel: Sagalana — https://www.youtube.com/@sagalana8347
 */
/*
 * Penghitung Putaran Roda Hamster — ESP32 + sensor Hall A3144 + LCD I2C
 *
 * Satu magnet kecil ditempel di roda hamster. Tiap magnet melewati
 * sensor Hall A3144, output sensor menarik GPIO27 ke LOW dan interrupt
 * ESP32 menambah hitungan satu putaran. LCD menampilkan jumlah putaran,
 * jarak tempuh, dan kecepatan sesaat. Tombol menolkan hitungan
 * (misalnya pagi hari sebelum hamster aktif lagi malamnya), dan buzzer
 * berbunyi pendek tiap kelipatan 1000 putaran.
 *
 * Wiring:
 *   A3144 VCC  -> 5V (VIN)      (A3144 butuh suplai 4,5-24 V)
 *   A3144 GND  -> GND
 *   A3144 OUT  -> GPIO27, plus resistor pull-up 10k dari OUT ke 3V3
 *                 (output open-collector; pull-up ke 3V3 menjaga GPIO
 *                 tidak pernah melihat 5V)
 *   LCD I2C SDA -> GPIO21, SCL -> GPIO22, VCC -> 5V, GND -> GND
 *   Buzzer pasif + -> GPIO25, - -> GND
 *   Tombol -> GPIO32 dan GND (pull-up internal)
 *
 * Catatan magnet: A3144 unipolar, hanya bereaksi pada satu kutub
 * (kutub selatan menghadap muka bertanda sensor). Bila tidak terdeteksi,
 * balik magnetnya. Jarak magnet ke sensor sekitar 5-10 mm.
 */

// ===================== KONFIGURASI =====================
constexpr int PIN_HALL = 27;
constexpr int PIN_BUZZER = 25;
constexpr int PIN_TOMBOL = 32;
constexpr int PIN_SDA = 21;
constexpr int PIN_SCL = 22;
constexpr uint8_t ALAMAT_LCD = 0x27;

constexpr float DIAMETER_RODA_CM = 20.0f;
constexpr unsigned long JARAK_MINIMUM_MS = 30;
constexpr unsigned long KELIPATAN_BIP = 1000;
constexpr unsigned long LCD_SEGAR_MS = 250;
constexpr unsigned long DEBOUNCE_TOMBOL_MS = 50;
// =======================================================

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(ALAMAT_LCD, 16, 2);

volatile unsigned long jumlahPutaran = 0;
volatile unsigned long pulsaTerakhirMs = 0;
volatile unsigned long selangTerakhirMs = 0;

unsigned long putaranDitampilkan = 0;
unsigned long bipTerakhir = 0;
unsigned long lcdTerakhirMs = 0;
bool tombolTerakhir = HIGH;
unsigned long tombolBerubahMs = 0;

void IRAM_ATTR magnetLewat() {
  unsigned long sekarang = millis();
  unsigned long selang = sekarang - pulsaTerakhirMs;
  if (pulsaTerakhirMs != 0 && selang < JARAK_MINIMUM_MS) {
    return;
  }
  if (pulsaTerakhirMs != 0) {
    selangTerakhirMs = selang;
  }
  pulsaTerakhirMs = sekarang;
  jumlahPutaran++;
}

float kelilingRodaMeter() {
  return 3.14159265f * DIAMETER_RODA_CM / 100.0f;
}

float jarakMeter(unsigned long putaran) {
  return putaran * kelilingRodaMeter();
}

float kecepatanKmPerJam() {
  if (selangTerakhirMs == 0 || millis() - pulsaTerakhirMs > 3000) {
    return 0.0f;
  }
  float meterPerDetik = kelilingRodaMeter() * 1000.0f / selangTerakhirMs;
  return meterPerDetik * 3.6f;
}

void bunyiBip() {
  tone(PIN_BUZZER, 2000, 120);
}

void tampilkanLcd() {
  unsigned long putaran = jumlahPutaran;
  float jarak = jarakMeter(putaran);
  char baris1[17];
  char baris2[17];
  snprintf(baris1, sizeof(baris1), "Putaran: %lu", putaran);
  if (jarak < 1000.0f) {
    snprintf(baris2, sizeof(baris2), "%.0fm  %.1fkm/j", jarak, kecepatanKmPerJam());
  } else {
    snprintf(baris2, sizeof(baris2), "%.2fkm %.1fkm/j", jarak / 1000.0f, kecepatanKmPerJam());
  }
  lcd.setCursor(0, 0);
  lcd.print(baris1);
  for (int i = strlen(baris1); i < 16; i++) lcd.print(' ');
  lcd.setCursor(0, 1);
  lcd.print(baris2);
  for (int i = strlen(baris2); i < 16; i++) lcd.print(' ');
}

void nolkanHitungan() {
  noInterrupts();
  jumlahPutaran = 0;
  selangTerakhirMs = 0;
  pulsaTerakhirMs = 0;
  interrupts();
  bipTerakhir = 0;
  putaranDitampilkan = 0;
  Serial.println("Hitungan dinolkan.");
  bunyiBip();
  tampilkanLcd();
}

void periksaTombol() {
  bool sekarang = digitalRead(PIN_TOMBOL);
  if (sekarang != tombolTerakhir) {
    tombolBerubahMs = millis();
    tombolTerakhir = sekarang;
  }
  static bool sudahDitekan = false;
  if (sekarang == LOW && !sudahDitekan && millis() - tombolBerubahMs >= DEBOUNCE_TOMBOL_MS) {
    sudahDitekan = true;
    nolkanHitungan();
  }
  if (sekarang == HIGH) {
    sudahDitekan = false;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_HALL, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_TOMBOL, INPUT_PULLUP);
  Wire.begin(PIN_SDA, PIN_SCL);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Roda Hamster");
  lcd.setCursor(0, 1);
  lcd.print("Putaran: 0");
  attachInterrupt(digitalPinToInterrupt(PIN_HALL), magnetLewat, FALLING);
  Serial.printf("Siap. Diameter roda %.1f cm, keliling %.1f cm.\n", DIAMETER_RODA_CM, kelilingRodaMeter() * 100.0f);
}

void loop() {
  periksaTombol();
  unsigned long putaran = jumlahPutaran;
  if (putaran != putaranDitampilkan) {
    putaranDitampilkan = putaran;
    Serial.printf("Putaran %lu, jarak %.1f m, kecepatan %.1f km/jam\n", putaran, jarakMeter(putaran), kecepatanKmPerJam());
    if (putaran / KELIPATAN_BIP > bipTerakhir) {
      bipTerakhir = putaran / KELIPATAN_BIP;
      bunyiBip();
    }
  }
  if (millis() - lcdTerakhirMs >= LCD_SEGAR_MS) {
    lcdTerakhirMs = millis();
    tampilkanLcd();
  }
}
