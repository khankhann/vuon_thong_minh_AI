#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// CẤU HÌNH CÁC CHÂN 
#define SS_PIN      10      // Cho RFID
#define RST_PIN     9       // Cho RFID
#define SERVO_PIN   3       // Cho Servo cửa
#define SOIL_PIN    A0      // Cho cảm biến độ ẩm đất
#define PUMP_PIN    7       // << THÊM MỚI: Cho Rơ-le máy bơm

// KHỞI TẠO ĐỐI TƯỢNG 
MFRC522 mfrc522(SS_PIN, RST_PIN);
Servo myservo;
LiquidCrystal_I2C lcd(0x27, 16, 2);

//  BIẾN TRẠNG THÁI 
bool servoState = false; // false: đóng, true: mở
bool isPumpOn = false;   // THÊM MỚI: Trạng thái máy bơm

void setup() {
  Serial.begin(9600);
  SPI.begin();
  mfrc522.PCD_Init();
  
  myservo.attach(SERVO_PIN);
  myservo.write(0); // Ban đầu đóng cửa

  pinMode(PUMP_PIN, OUTPUT);      // THÊM MỚI
  digitalWrite(PUMP_PIN, HIGH);   // THÊM MỚI: Tắt bơm ban đầu

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Bat dau ");
  delay(1500);
  lcd.clear();
}

void loop() {
  // TÁC VỤ 1: Đọc cảm biến và cập nhật LCD (giữ nguyên)
  int soil = analogRead(SOIL_PIN);
  updateLCD(soil, servoState, isPumpOn); // Thêm trạng thái bơm vào LCD

  // TÁC VỤ 2: Kiểm tra RFID (giữ nguyên)
  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    handleRFID();
  }

  // TÁC VỤ 3: Lắng nghe lệnh từ Jetson Nano << THÊM MỚI
  handleJetsonCommands(soil);
}

// CÁC HÀM CHỨC NĂNG

// Hàm xử lý lệnh từ Jetson << THÊM MỚI
void handleJetsonCommands(int currentSoilValue) {
  if (Serial.available() > 0) {
    char command = Serial.read();
    if (command == 'B') {
      isPumpOn = !isPumpOn;
      digitalWrite(PUMP_PIN, isPumpOn ? LOW : HIGH);
      Serial.println(isPumpOn ? "Xac nhan: BOM DA BAT" : "Xac nhan: BOM DA TAT");
    } else if (command == 'C') {
      String sensorData = "Do am dat: " + String(currentSoilValue);
      Serial.println(sensorData);
    }
  }
}

// Hàm xử lý RFID (tách ra từ loop() cho gọn)
void handleRFID() {
    String uid = "";
    for (byte i = 0; i < mfrc522.uid.size; i++) {
        uid += (mfrc522.uid.uidByte[i] < 0x10 ? "0" : "");
        uid += String(mfrc522.uid.uidByte[i], HEX);
    }
    uid.toUpperCase();

    if (uid == "B262CC01") { // Thay bằng UID của bạn
        servoState = true;
        myservo.write(105);
        delay(3000);
        myservo.write(0);
        servoState = false;
    }
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
}


// Hàm cập nhật LCD (thêm trạng thái bơm)
void updateLCD(int soil, bool state, bool pumpState) {
    lcd.setCursor(0, 0);
    lcd.print("Nhom 8: ");

    lcd.setCursor(0, 1);
    lcd.print("Do am dat: ");
    lcd.print(soil);
    lcd.print("   "); // Xóa phần dư
}
