#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Konfigurasi Hardware sesuai rangkaian fisik Anda
LiquidCrystal_I2C lcd(0x27, 16, 2);
const uint8_t PIN_SENSOR_GAS = A0;
const uint8_t PIN_BUZZER     = 12;

// Parameter Filtering & Deteksi Adaptif (Kebal perubahan tegangan USB/Adaptor)
float nilaiHalus      = 0.0;
float baselineAdaptif = 0.0;
bool  sistemSiap      = false;

// Ambang batas sensitivitas gas mancis (Butana/Propana)
const int AMBANG_WASPADA = 8;
const int AMBANG_BAHAYA  = 16;

// Manajemen waktu non-blocking
unsigned long waktuBacaSensor = 0;
unsigned long waktuUpdateLCD  = 0;
int frekuensiBuzzerAktif      = 0;

// Karakter Wajah Ekspresif 16x2 LCD
byte mataNormal[8]     = {B01110, B10001, B00000, B01110, B11011, B11111, B01110, B00000};
byte mataPanikKiri[8]  = {B00011, B01100, B00000, B01110, B10001, B10101, B10001, B01110};
byte mataPanikKanan[8] = {B11000, B00110, B00000, B01110, B10001, B10101, B10001, B01110};
byte mulutNormal[8]    = {B00000, B00000, B11111, B00000, B00000, B00000, B00000, B00000};
byte mulutKaget[8]     = {B00000, B01110, B10001, B10001, B01110, B00000, B00000, B00000};

void kendalikanBuzzer(int frekuensi) {
  if (frekuensi == frekuensiBuzzerAktif) return;
  frekuensiBuzzerAktif = frekuensi;
  if (frekuensi > 0) {
    tone(PIN_BUZZER, frekuensi);
  } else {
    noTone(PIN_BUZZER);
  }
}

void renderWajah(byte mataKiri, byte mataKanan, byte mulut) {
  lcd.setCursor(12, 0);
  lcd.write(mataKiri);
  lcd.print("  ");
  lcd.write(mataKanan);

  lcd.setCursor(12, 1);
  lcd.print(" ");
  lcd.write(mulut);
  lcd.print("  ");
}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_SENSOR_GAS, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  noTone(PIN_BUZZER);

  // Inisialisasi LCD I2C
  Wire.begin();
  lcd.init();
  lcd.backlight();

  lcd.createChar(0, mataNormal);
  lcd.createChar(1, mataPanikKiri);
  lcd.createChar(2, mataPanikKanan);
  lcd.createChar(3, mulutNormal);
  lcd.createChar(4, mulutKaget);

  // Pengambilan sampel awal instan (200ms) agar langsung siap pakai
  long akumulasi = 0;
  for (int i = 0; i < 20; i++) {
    akumulasi += analogRead(PIN_SENSOR_GAS);
    delay(10);
  }
  nilaiHalus      = akumulasi / 20.0;
  baselineAdaptif = nilaiHalus;
  sistemSiap      = true;

  // Konfirmasi audio bahwa pin 12 & buzzer aktif
  tone(PIN_BUZZER, 2200, 120);
  delay(150);
  noTone(PIN_BUZZER);
}

void loop() {
  unsigned long sekarang = millis();

  // 1. Akuisisi & Filtering Sinyal Sensor setiap 20ms (50Hz)
  if (sekarang - waktuBacaSensor >= 20) {
    waktuBacaSensor = sekarang;
    int raw = analogRead(PIN_SENSOR_GAS);

    // Filter EMA untuk menghilangkan noise listrik adaptor/USB
    nilaiHalus = (0.35 * raw) + (0.65 * nilaiHalus);

    // Deteksi apakah pin A0 mengambang/terputus (nilai ekstrem < 15 atau > 1015)
    bool sensorTerputus = (raw < 15 || raw > 1015);

    if (!sensorTerputus) {
      // Sesuaikan baseline perlahan hanya saat kondisi udara tenang (tidak ada lonjakan gas)
      float selisihSementara = nilaiHalus - baselineAdaptif;
      if (selisihSementara < AMBANG_WASPADA) {
        baselineAdaptif = (0.02 * nilaiHalus) + (0.98 * baselineAdaptif);
      }
    }
  }

  // 2. Evaluasi Status Bahaya
  int nilaiAktual = (int)round(nilaiHalus);
  int selisih     = (int)round(nilaiHalus - baselineAdaptif);
  if (selisih < 0) selisih = 0;

  bool sensorError = (nilaiAktual < 15 || nilaiAktual > 1015);
  bool bahaya      = (!sensorError) && (selisih >= AMBANG_BAHAYA);
  bool waspada     = (!sensorError) && (selisih >= AMBANG_WASPADA) && !bahaya;

  int persentaseGas = 0;
  if (!sensorError) {
    persentaseGas = constrain(map(selisih, 0, AMBANG_BAHAYA + 6, 0, 100), 0, 100);
  }

  // 3. Kontrol Sirine Buzzer Real-Time
  if (bahaya) {
    // Sirine darurat 2 nada cepat
    kendalikanBuzzer(((sekarang / 110) % 2 == 0) ? 2500 : 1700);
  } else if (waspada) {
    // Peringatan bip berkala
    kendalikanBuzzer(((sekarang / 250) % 2 == 0) ? 2000 : 0);
  } else {
    kendalikanBuzzer(0);
  }

  // 4. Pembaruan Layar LCD & Serial Monitor setiap 150ms
  if (sekarang - waktuUpdateLCD >= 150) {
    waktuUpdateLCD = sekarang;

    // Kirim data diagnostik ke Serial Monitor (9600 baud)
    Serial.print("RAW_A0:");
    Serial.print(nilaiAktual);
    Serial.print(" | BASE:");
    Serial.print((int)baselineAdaptif);
    Serial.print(" | DELTA:+");
    Serial.print(selisih);
    Serial.print(" | GAS:");
    Serial.print(persentaseGas);
    Serial.println("%");

    lcd.setCursor(0, 0);
    if (sensorError) {
      lcd.print("ERR PIN A0! ");
      lcd.setCursor(0, 1);
      lcd.print("VAL:");
      lcd.print(nilaiAktual);
      lcd.print(" CEK KABEL");
      renderWajah(1, 2, 4);
    } else {
      lcd.print("GAS:");
      lcd.print(persentaseGas);
      lcd.print("%  ");
      if (persentaseGas < 10) lcd.print(" ");

      lcd.setCursor(0, 1);
      if (bahaya) {
        lcd.print("BAHAYA! +");
        lcd.print(selisih);
        lcd.print("   ");
        renderWajah(1, 2, ((sekarang / 150) % 2 == 0) ? 4 : 3);
      } else if (waspada) {
        lcd.print("WASPADA +");
        lcd.print(selisih);
        lcd.print("   ");
        renderWajah(0, 0, 3);
      } else {
        lcd.print("AMAN    +");
        lcd.print(selisih);
        lcd.print("   ");
        renderWajah(0, 0, 3);
      }
    }
  }
}