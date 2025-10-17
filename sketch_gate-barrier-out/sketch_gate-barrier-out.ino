#include <SPI.h>
#include <MFRC522.h>
#include <ESP32Servo.h>   // pakai ini untuk ESP32

// --- RFID ---
#define SS_PIN 21
#define RST_PIN 22
MFRC522 mfrc522(SS_PIN, RST_PIN);

// --- Ultrasonic ---
#define TRIG_PIN 4
#define ECHO_PIN 5

// --- Servo ---
Servo gateServo;
#define SERVO_PIN 13

// --- Buzzer ---
#define BUZZER_PIN 27   // buzzer 2 kabel

// --- Variabel ---
const int openAngle = 90;   // posisi terbuka
const int closeAngle = 0;   // posisi tertutup

bool isGateOpen = false;
bool carDetected = false;   // status mobil (ada / tidak)

// --- Fungsi Ultrasonic ---
long readUltrasonic() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // timeout 30ms
  long distance = duration * 0.034 / 2;
  return distance;
}

// --- Fungsi RFID ---
String readRFID() {
  if (!mfrc522.PICC_IsNewCardPresent()) return "";
  if (!mfrc522.PICC_ReadCardSerial()) return "";

  String content = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    content.concat(String(mfrc522.uid.uidByte[i] < 0x10 ? "0" : ""));
    content.concat(String(mfrc522.uid.uidByte[i], HEX));
    if (i != mfrc522.uid.size - 1) content.concat(" ");
  }
  content.toUpperCase();

  Serial.print("UID Kartu: ");
  Serial.println(content);

  // hentikan komunikasi dengan kartu setelah dibaca
  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();

  return content;
}

// --- Fungsi Buzzer (bunyi n kali) ---
void beepBuzzer(int times, int duration) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(duration);
    digitalWrite(BUZZER_PIN, LOW);
    delay(duration);  // jeda antar bunyi
  }
}

void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  gateServo.attach(SERVO_PIN, 500, 2400); 
  gateServo.write(closeAngle); // mulai tertutup
  Serial.println("System Ready - Scan kartu untuk keluar");
}

void loop() {
  long distance = readUltrasonic();

  // mobil baru terdeteksi
  if (!carDetected && distance > 0 && distance < 30) {
    carDetected = true;
    Serial.println("Mobil terdeteksi, tunggu kartu RFID...");
  }

  // kalau ada mobil, cek RFID
  if (carDetected && !isGateOpen) {
    String uid = readRFID();
    if (uid != "") {
      Serial.println("Kartu terdeteksi, gate terbuka!");
      beepBuzzer(2, 150); // 🔔 bunyi 2x saat tapping
      gateServo.write(openAngle);
      isGateOpen = true;
      delay(5000); // gate terbuka 5 detik
    }
  }

  // mobil pergi, reset status
  if (carDetected && distance > 50) {
    Serial.println("Mobil keluar, gate menutup...");
    gateServo.write(closeAngle);
    isGateOpen = false;
    carDetected = false;
    delay(2000);
  }

  delay(100); // beri jeda kecil supaya loop lebih stabil
}
