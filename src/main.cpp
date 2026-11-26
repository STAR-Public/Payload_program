#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// 依照電路圖定義 SPI 腳位 (SD 卡)
#define CS_PIN   5
#define SCK_PIN  8
#define MISO_PIN 9
#define MOSI_PIN 10

// 依照電路圖定義 I2C 腳位 (MPU6050)
#define I2C_SDA  6
#define I2C_SCL  7

Adafruit_MPU6050 mpu;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // 1. 初始化 I2C (MPU6050)
  Wire.begin(I2C_SDA, I2C_SCL);
  if (!mpu.begin(0x68, &Wire)) {
    Serial.println("找不到 MPU6050！請檢查 GPIO 6 (SDA) 與 GPIO 7 (SCL)。");
  } else {
    Serial.println("MPU6050 初始化成功！");
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  }

  // 2. 初始化 SPI (SD 卡)
  SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN, CS_PIN);

  // 先用 4MHz 測試掛載穩定度
  if (!SD.begin(CS_PIN, SPI, 4000000)) {
    Serial.println("SD 卡掛載失敗！停機檢查。");
    while (1) {
      delay(100);
    }
  }

  Serial.println("SD 卡初始化成功！");

  // 建立 CSV 標頭
  File file = SD.open("/flight_log.csv", FILE_WRITE);
  if (file) {
    file.println("Time_ms,AccX,AccY,AccZ,GyroX,GyroY,GyroZ");
    file.close();
    Serial.println("成功建立 /flight_log.csv");
  }
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  // 組合 CSV 格式字串
  String dataString = String(millis()) + "," +
                      String(a.acceleration.x, 2) + "m/s^2," +
                      String(a.acceleration.y, 2) + "," +
                      String(a.acceleration.z, 2) + "," +
                      String(g.gyro.x, 2) + "," +
                      String(g.gyro.y, 2) + "," +
                      String(g.gyro.z, 2);

  // 寫入 SD 卡
  File file = SD.open("/flight_log.csv", FILE_APPEND);
  if (file) {
    file.println(dataString);
    file.close();
    Serial.println("已寫入: " + dataString);
  } else {
    Serial.println("開啟檔案失敗");
  }

  delay(100); // 10Hz 取樣率
}