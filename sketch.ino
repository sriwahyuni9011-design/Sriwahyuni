#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>

// LCD I2C
LiquidCrystal_I2C lcd(0x27, 16, 2);

// PIN ESP32
#define PIR_PIN     18
#define LDR_PIN     34
#define TRIG_PIN     5
#define ECHO_PIN    19
#define SERVO_PIN   23
#define LED_PIN      4
#define BUZZER_PIN  25

// Objek servo
Servo tutupSampah;

// Pengaturan sistem
const int BATAS_GELAP = 1800;
const int BATAS_PENUH = 15;  // Jarak dalam cm
const int SUDUT_TUTUP = 0;
const int SUDUT_BUKA = 90;

unsigned long waktuGerakTerakhir = 0;
unsigned long waktuLCD = 0;
unsigned long waktuBuzzer = 0;

bool tutupTerbuka = false;
bool statusBuzzer = false;
int jarakSampah = 0;

// Fungsi membaca jarak ultrasonik
int bacaJarak() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long durasi = pulseIn(ECHO_PIN, HIGH, 30000);

  if (durasi == 0) {
    return 999;
  }

  return durasi * 0.0343 / 2;
}

void setup() {
  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // LCD
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  // Servo
  tutupSampah.setPeriodHertz(50);
  tutupSampah.attach(SERVO_PIN, 500, 2400);
  tutupSampah.write(SUDUT_TUTUP);

  lcd.setCursor(0, 0);
  lcd.print("SMART TRASH BIN");
  lcd.setCursor(0, 1);
  lcd.print("Sistem Aktif...");
  delay(2000);
  lcd.clear();
}

void loop() {

  // 1. Membaca sensor gerak PIR
  int gerakan = digitalRead(PIR_PIN);

  // 2. Membaca sensor cahaya
  int cahaya = analogRead(LDR_PIN);

  // 3. Membaca sensor ultrasonik
  jarakSampah = bacaJarak();

  // 4. Lampu otomatis berdasarkan cahaya
  // Nilai LDR rendah = gelap pada pengaturan ini
  const int BATAS_GELAP = 1800;

// Lampu otomatis
if (cahaya > BATAS_GELAP) {
  digitalWrite(LED_PIN, HIGH);  // Gelap: lampu ON
} else {
  digitalWrite(LED_PIN, LOW);   // Terang: lampu OFF
}

  // 5. Memeriksa apakah sampah penuh
  bool sampahPenuh =
      (jarakSampah <= BATAS_PENUH);

  // 6. Kontrol tutup otomatis
  // Jika penuh, tutup tidak dibuka
  if (sampahPenuh) {
    tutupSampah.write(SUDUT_TUTUP);
    tutupTerbuka = false;
  } 
  else {
    if (gerakan == HIGH) {
      waktuGerakTerakhir = millis();

      if (!tutupTerbuka) {
        tutupSampah.write(SUDUT_BUKA);
        tutupTerbuka = true;
      }
    }

    // Tutup setelah 3 detik tanpa gerakan
    if (tutupTerbuka &&
        millis() - waktuGerakTerakhir >= 3000) {
      tutupSampah.write(SUDUT_TUTUP);
      tutupTerbuka = false;
    }
  }

  // 7. Alarm buzzer jika penuh
  if (sampahPenuh) {
    if (millis() - waktuBuzzer >= 500) {
      waktuBuzzer = millis();
      statusBuzzer = !statusBuzzer;

      if (statusBuzzer) {
        tone(BUZZER_PIN, 2000);
      } else {
        noTone(BUZZER_PIN);
      }
    }
  } else {
    noTone(BUZZER_PIN);
    statusBuzzer = false;
  }

  // 8. Menampilkan informasi pada LCD
  if (millis() - waktuLCD >= 300) {
    waktuLCD = millis();

    lcd.setCursor(0, 0);

    if (sampahPenuh) {
      lcd.print("SAMPAH: PENUH   ");
    } else {
      lcd.print("Jarak:");
      lcd.print(jarakSampah);
      lcd.print(" cm     ");
    }

    lcd.setCursor(0, 1);

    if (sampahPenuh) {
      lcd.print("KOSONGKAN BIN!  ");
    } else if (tutupTerbuka) {
      lcd.print("Tutup: TERBUKA  ");
    } else if (gerakan == HIGH) {
      lcd.print("Gerakan Terdeteksi");
    } else {
      lcd.print("Tutup: TERTUTUP ");
    }
  }

  // 9. Monitoring melalui Serial Monitor
  Serial.print("PIR: ");
  Serial.print(gerakan);

  Serial.print(" | LDR: ");
  Serial.print(cahaya);

  Serial.print(" | Jarak: ");
  Serial.print(jarakSampah);

  Serial.print(" cm | Sampah: ");
  Serial.println(sampahPenuh ? "PENUH" : "NORMAL");

  delay(50);
}