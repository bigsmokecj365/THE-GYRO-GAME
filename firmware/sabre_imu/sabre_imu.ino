/*
 * Plazma Kılıç — kabza yazılımı
 * Kart  : Seeed Studio XIAO ESP32S3
 * Sensör: MPU6050 (GY-521)
 *
 * Bağlantı:
 *   MPU6050 VCC -> 3V3
 *   MPU6050 GND -> GND
 *   MPU6050 SDA -> D4 (GPIO5)
 *   MPU6050 SCL -> D5 (GPIO6)
 *   Buton (tetik): D1 (GPIO2) <-> GND   (dahili pull-up kullanılır)
 *       Oyun tarafında:
 *       kısa basış        = kılıç: aç/kapat   | silah: ateş (basıldığı an)
 *       çift basış        = kılıç <-> silah değiştir
 *       1 sn basılı tut   = yönü merkezle (kabzayı ekrana doğru tutarken)
 *
 * Arduino IDE ayarları:
 *   Kart: "XIAO_ESP32S3"  |  USB CDC On Boot: "Enabled"
 *
 * Çıktı (USB seri, ~100 Hz):
 *   Q,w,x,y,z,gyro    -> yön kuaterniyonu (Madgwick filtresi) + açısal hız (rad/s)
 *   E,3               -> buton basıldı (tetik, anında gönderilir)
 *   E,4               -> buton bırakıldı
 *   #...              -> bilgi mesajı
 * Giriş:
 *   'c' -> jiroskop kalibrasyonu (kabzayı sabit tut)
 *   'r' -> yönü ivmeölçerden yeniden başlat
 */
#include <Arduino.h>
#include <Wire.h>

static const uint8_t MPU_ADDR = 0x68;   // AD0 GND'de ise 0x68, 3V3'te ise 0x69
static const int PIN_SDA = 5;           // D4
static const int PIN_SCL = 6;           // D5
static const int PIN_BTN = 2;           // D1
static const int PIN_BOOT = 0;          // kart üstündeki BOOT tuşu (harici buton yoksa tetik olarak kullanılır)
#ifndef LED_BUILTIN
#define LED_BUILTIN 21
#endif

// ±2000 °/s ve ±8 g aralıkları (hızlı kılıç savurmaları için)
static const float GYRO_SCALE = (2000.0f / 32768.0f) * (PI / 180.0f); // rad/s
static const float ACC_SCALE  = 8.0f / 32768.0f;                      // g

static float q0 = 1, q1 = 0, q2 = 0, q3 = 0;
static float gbx = 0, gby = 0, gbz = 0;      // jiroskop sapması
static float beta = 1.0f;                    // açılışta hızlı yakınsama, sonra düşer
static uint32_t betaUntil = 0;

// ---------------- MPU6050 ----------------
static void mpuWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

static bool mpuRead(uint8_t reg, uint8_t *buf, uint8_t n) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)MPU_ADDR, (int)n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

static bool readImu(float &ax, float &ay, float &az, float &gx, float &gy, float &gz) {
  uint8_t b[14];
  if (!mpuRead(0x3B, b, 14)) return false;
  int16_t rax = (b[0] << 8) | b[1];
  int16_t ray = (b[2] << 8) | b[3];
  int16_t raz = (b[4] << 8) | b[5];
  int16_t rgx = (b[8] << 8) | b[9];
  int16_t rgy = (b[10] << 8) | b[11];
  int16_t rgz = (b[12] << 8) | b[13];
  // I2C bozulması: tüm baytlar 0xFF ya da 0x00 gelirse (gevşek kablo / lehim köprüsü) örneği at
  bool allFF = true, all00 = true;
  for (int i = 0; i < 14; i++) { if (b[i] != 0xFF) allFF = false; if (b[i] != 0x00) all00 = false; }
  if (allFF || all00) return false;
  ax = rax * ACC_SCALE;  ay = ray * ACC_SCALE;  az = raz * ACC_SCALE;
  gx = rgx * GYRO_SCALE; gy = rgy * GYRO_SCALE; gz = rgz * GYRO_SCALE;
  float an = ax * ax + ay * ay + az * az;
  if (an < 0.04f) return false;                 // ivme ~0: anlamsız okuma
  return true;
}

static bool mpuInit() {
  uint8_t who = 0;
  if (!mpuRead(0x75, &who, 1)) return false;
  Serial.printf("#MPU WHO_AM_I=0x%02X\n", who);
  mpuWrite(0x6B, 0x80);  // reset
  delay(100);
  mpuWrite(0x6B, 0x01);  // uyan, saat kaynağı: gyro X PLL
  delay(10);
  mpuWrite(0x19, 0x00);  // örnekleme bölücü
  mpuWrite(0x1A, 0x03);  // DLPF ~44 Hz
  mpuWrite(0x1B, 0x18);  // gyro ±2000 °/s
  mpuWrite(0x1C, 0x10);  // ivme ±8 g
  return true;
}

// ---------------- Yön ----------------
static void initFromAccel() {
  float ax, ay, az, gx, gy, gz;
  float sx = 0, sy = 0, sz = 0;
  int n = 0;
  for (int i = 0; i < 50; i++) {
    if (readImu(ax, ay, az, gx, gy, gz)) { sx += ax; sy += ay; sz += az; n++; }
    delay(2);
  }
  if (!n) return;
  sx /= n; sy /= n; sz /= n;
  float roll  = atan2f(sy, sz);
  float pitch = atan2f(-sx, sqrtf(sy * sy + sz * sz));
  float cr = cosf(roll * 0.5f), sr = sinf(roll * 0.5f);
  float cp = cosf(pitch * 0.5f), sp = sinf(pitch * 0.5f);
  q0 = cr * cp; q1 = sr * cp; q2 = cr * sp; q3 = -sr * sp;
  beta = 1.0f;
  betaUntil = millis() + 1500;
}

// Açılış kalibrasyonu: kabza oynatılırsa ölçüm reddedilir ve tekrarlanır (yanlış sapma = sürekli kayma)
static void calibrateGyro() {
  Serial.println("#Kalibrasyon: kabzayi sabit tut...");
  float ax, ay, az, gx, gy, gz;
  for (int attempt = 0; attempt < 6; attempt++) {
    digitalWrite(LED_BUILTIN, LOW);
    double sx = 0, sy = 0, sz = 0, qx = 0, qy = 0, qz = 0;
    int n = 0;
    delay(300);
    for (int i = 0; i < 600; i++) {
      if (readImu(ax, ay, az, gx, gy, gz)) { sx += gx; sy += gy; sz += gz; qx += gx * gx; qy += gy * gy; qz += gz * gz; n++; }
      delay(2);
    }
    digitalWrite(LED_BUILTIN, HIGH);
    if (n < 300) continue;
    double mx = sx / n, my = sy / n, mz = sz / n;
    double var = (qx / n - mx * mx) + (qy / n - my * my) + (qz / n - mz * mz);
    if (var < 0.0004 || attempt == 5) {            // standart sapma < ~1.1 °/s: kabza gerçekten sabit
      gbx = mx; gby = my; gbz = mz;
      Serial.printf("#Gyro sapmasi: %.4f %.4f %.4f rad/s (gurultu %.4f)%s\n", gbx, gby, gbz, sqrt(var), var < 0.0004 ? "" : " — kabza hareketliydi, otomatik duzeltme devam edecek");
      break;
    }
    Serial.println("#Kabza hareket etti, kalibrasyon tekrarlaniyor: sabit tut...");
    for (int k = 0; k < 6; k++) { digitalWrite(LED_BUILTIN, k & 1); delay(80); }
  }
  initFromAccel();
}

// Çalışırken sapma takibi: kabza hareketsiz durdukça jiroskop sapması yavaşça yeniden öğrenilir.
// MPU6050 ısındıkça sapması değişir; açılıştaki tek ölçüm dakikalar içinde eskir ve yön (yaw) kayar.
static uint16_t stillCount = 0;
static void trackBias(float rgx, float rgy, float rgz, float an) {
  float cx = rgx - gbx, cy = rgy - gby, cz = rgz - gbz;
  bool still = (cx * cx + cy * cy + cz * cz) < (0.035f * 0.035f) && fabsf(an - 1.0f) < 0.04f;
  if (!still) { stillCount = 0; return; }
  if (stillCount < 1000) stillCount++;
  if (stillCount < 250) return;                 // ~0,5 sn kesintisiz hareketsizlik
  const float a = 0.002f;                       // ~1 sn zaman sabiti
  gbx += a * cx; gby += a * cy; gbz += a * cz;
}

// Sensör güç dalgalanmasıyla sıfırlanırsa varsayılan ±250 °/s aralığına döner: dönüşler 8 kat büyük
// okunur ve yön bir anda kayar. Ayarları düzenli kontrol edip gerekirse yeniden yazarız.
static void checkMpuConfig() {
  static uint32_t lastCheck = 0;
  if (millis() - lastCheck < 500) return;
  lastCheck = millis();
  uint8_t g = 0, a = 0;
  if (!mpuRead(0x1B, &g, 1) || !mpuRead(0x1C, &a, 1)) return;
  if ((g & 0x18) != 0x18 || (a & 0x18) != 0x10) {
    Serial.println("#UYARI: MPU6050 sifirlanmis (guc/kablo?), ayarlar yeniden yaziliyor");
    mpuInit();
    initFromAccel();
  }
}

static inline float invSqrt(float x) { return 1.0f / sqrtf(x); }

// Madgwick IMU (6 eksen) filtresi. Savurma sırasında ivmeölçer 1 g'den çok
// saparsa (merkezkaç kuvveti) sadece jiroskop entegrasyonu yapılır.
static void madgwick(float gx, float gy, float gz, float ax, float ay, float az, float dt, bool useAcc) {
  float qDot1 = 0.5f * (-q1 * gx - q2 * gy - q3 * gz);
  float qDot2 = 0.5f * ( q0 * gx + q2 * gz - q3 * gy);
  float qDot3 = 0.5f * ( q0 * gy - q1 * gz + q3 * gx);
  float qDot4 = 0.5f * ( q0 * gz + q1 * gy - q2 * gx);

  if (useAcc && !((ax == 0.0f) && (ay == 0.0f) && (az == 0.0f))) {
    float r = invSqrt(ax * ax + ay * ay + az * az);
    ax *= r; ay *= r; az *= r;
    float _2q0 = 2.0f * q0, _2q1 = 2.0f * q1, _2q2 = 2.0f * q2, _2q3 = 2.0f * q3;
    float _4q0 = 4.0f * q0, _4q1 = 4.0f * q1, _4q2 = 4.0f * q2;
    float _8q1 = 8.0f * q1, _8q2 = 8.0f * q2;
    float q0q0 = q0 * q0, q1q1 = q1 * q1, q2q2 = q2 * q2, q3q3 = q3 * q3;
    float s0 = _4q0 * q2q2 + _2q2 * ax + _4q0 * q1q1 - _2q1 * ay;
    float s1 = _4q1 * q3q3 - _2q3 * ax + 4.0f * q0q0 * q1 - _2q0 * ay - _4q1 + _8q1 * q1q1 + _8q1 * q2q2 + _4q1 * az;
    float s2 = 4.0f * q0q0 * q2 + _2q0 * ax + _4q2 * q3q3 - _2q3 * ay - _4q2 + _8q2 * q1q1 + _8q2 * q2q2 + _4q2 * az;
    float s3 = 4.0f * q1q1 * q3 - _2q1 * ax + 4.0f * q2q2 * q3 - _2q2 * ay;
    float n = s0 * s0 + s1 * s1 + s2 * s2 + s3 * s3;
    if (n > 0) {
      r = invSqrt(n);
      s0 *= r; s1 *= r; s2 *= r; s3 *= r;
      qDot1 -= beta * s0; qDot2 -= beta * s1; qDot3 -= beta * s2; qDot4 -= beta * s3;
    }
  }
  q0 += qDot1 * dt; q1 += qDot2 * dt; q2 += qDot3 * dt; q3 += qDot4 * dt;
  float r = invSqrt(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3);
  q0 *= r; q1 *= r; q2 *= r; q3 *= r;
}

// ---------------- Buton ----------------
static void handleButton() {
  // Zamanlama (kısa/uzun/çift basış) oyun tarafında yapılır; burada sadece
  // titreşimden arındırılmış bas/bırak olayları anında gönderilir.
  static bool down = false;
  static uint32_t lastChange = 0;
  bool pressed = digitalRead(PIN_BTN) == LOW || digitalRead(PIN_BOOT) == LOW;
  uint32_t now = millis();
  if (pressed != down && now - lastChange > 15) {
    lastChange = now;
    down = pressed;
    Serial.print(down ? "E,3\n" : "E,4\n");
  }
}

static void handleSerialIn() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'c' || c == 'C') calibrateGyro();
    else if (c == 'r' || c == 'R') initFromAccel();
  }
}

// ---------------- Arduino ----------------
void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  delay(400);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  while (!mpuInit()) {
    Serial.println("#HATA: MPU6050 bulunamadi (SDA=D4, SCL=D5, VCC=3V3 kontrol et)");
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    delay(500);
  }
  calibrateGyro();
  Serial.println("#Hazir");
}

void loop() {
  static uint32_t last = micros();
  static uint32_t lastOut = 0;
  handleSerialIn();
  handleButton();

  uint32_t now = micros();
  if (now - last < 2000) return;            // ~500 Hz filtre güncellemesi
  float dt = (now - last) * 1e-6f;
  last = now;
  if (dt > 0.05f) dt = 0.05f;

  checkMpuConfig();
  float ax, ay, az, gx, gy, gz;
  if (!readImu(ax, ay, az, gx, gy, gz)) return;
  float an = sqrtf(ax * ax + ay * ay + az * az);
  trackBias(gx, gy, gz, an);
  gx -= gbx; gy -= gby; gz -= gbz;

  if (betaUntil && millis() > betaUntil) { beta = 0.06f; betaUntil = 0; }
  bool useAcc = fabsf(an - 1.0f) < 0.25f;
  madgwick(gx, gy, gz, ax, ay, az, dt, useAcc);

  uint32_t ms = millis();
  if (ms - lastOut >= 10) {                 // 100 Hz çıktı
    lastOut = ms;
    float gm = sqrtf(gx * gx + gy * gy + gz * gz);
    char line[80];
    int len = snprintf(line, sizeof(line), "Q,%.5f,%.5f,%.5f,%.5f,%.2f\n", q0, q1, q2, q3, gm);
    // Bilgisayar okumuyorsa bloklanmamak için tampon kontrolü
    if (Serial.availableForWrite() >= len) Serial.write((const uint8_t *)line, len);
  }
}
