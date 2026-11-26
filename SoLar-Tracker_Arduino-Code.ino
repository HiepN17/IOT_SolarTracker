#include <Wire.h>
#include <DIYables_LCD_I2C.h>
#include <Servo.h>

/*
  SOLAR TRACKER 2 TRUC
  Arduino UNO R3

  4 LDR + 2 Servo SG90 + LCD 1602 I2C

  LDR:
    A0 = Tren trai
    A1 = Tren phai
    A2 = Duoi trai
    A3 = Duoi phai

  Servo:
    D9  = Ngang
    D10 = Doc

  LCD:
    SDA = SDA(Ar)/A4
    SCL = SDL(Ar)/A5

  Serial Monitor: 9600 baud

  T = Test servo
  A = Quay lai AUTO
*/

// ======================================
// 1. KHAI BAO PHAN CUNG
// ======================================

const byte LDR_TL = A0;
const byte LDR_TR = A1;
const byte LDR_BL = A2;
const byte LDR_BR = A3;

const byte PIN_NGANG = 9;
const byte PIN_DOC = 10;

Servo servoNgang;
Servo servoDoc;

DIYables_LCD_I2C lcd(0x27, 16, 2);

// ======================================
// 2. GOC SERVO
// ======================================

// Co the chinh rieng tung truc
const int GOC_MAC_DINH_NGANG = 120;
const int GOC_MAC_DINH_DOC = 120;

int gocNgang = GOC_MAC_DINH_NGANG;
int gocDoc = GOC_MAC_DINH_DOC;

// Gioi han mo rong - can dam bao khong ket
const int NGANG_MIN = 10;
const int NGANG_MAX = 170;

const int DOC_MIN = 10;
const int DOC_MAX = 170;

// Doi 1 thanh -1 neu quay nguoc
const int CHIEU_NGANG = 1;
const int CHIEU_DOC = 1;

// ======================================
// 3. CAM BIEN ANH SANG
// ======================================

const int NGUONG_CAN_BANG = 65;
const int NGUONG_TOI = 50;
const int NGUONG_SANG_LAI = 80;

const unsigned long THOI_GIAN_TOI = 5000;

const float ALPHA = 0.30;

float TL = 0;
float TR = 0;
float BL = 0;
float BR = 0;

int lechNgang = 0;
int lechDoc = 0;
int anhSangTB = 0;

// ======================================
// 4. TOC DO
// ======================================

const unsigned long CHU_KY_LDR = 20;

const unsigned long TOC_DO_NGANG = 24;

// Doc giu nguyen
const unsigned long TOC_DO_DOC = 20;

// Chong dao chieu ngang
const unsigned long CHONG_DAO_CHIEU = 100;

const unsigned long CHU_KY_LCD = 300;
const unsigned long CHU_KY_SERIAL = 500;
const unsigned long CHU_KY_DOI_LCD = 2000;

// ======================================
// 5. BIEN THOI GIAN
// ======================================

unsigned long lastLDR = 0;
unsigned long lastNgang = 0;
unsigned long lastDocServo = 0;
unsigned long lastLCD = 0;
unsigned long lastSerial = 0;
unsigned long lastDoiTrang = 0;

unsigned long batDauToi = 0;

// Bo nho chong dao chieu
unsigned long batDauHuongMoi = 0;

int huongNgangXacNhan = 0;
int huongNgangDeXuat = 0;

// ======================================
// 6. BIEN TRANG THAI
// ======================================

// 0 = AUTO
// 1 = LOW
// 2 = NIGHT
byte trangThai = 0;

byte trangLCD = 0;

bool dangChoToi = false;
bool cheDoNight = false;

int huongDoc = 0;
int buocDoc = 0;

// ======================================
// 7. DOC VA LOC LDR
// ======================================

void docLDR() {
  TL += ALPHA * (analogRead(LDR_TL) - TL);
  TR += ALPHA * (analogRead(LDR_TR) - TR);
  BL += ALPHA * (analogRead(LDR_BL) - BL);
  BR += ALPHA * (analogRead(LDR_BR) - BR);
}

// ======================================
// 8. TINH BUOC SERVO DOC
// ======================================

int tinhBuocDoc(int doLech) {

  if (doLech <= NGUONG_CAN_BANG)
    return 0;

  if (doLech >= 350)
    return 3;

  if (doLech >= 180)
    return 2;

  return 1;
}

// ======================================
// 9. KIEM TRA ANH SANG
// ======================================

void kiemTraAnhSang(unsigned long now) {

  anhSangTB = (int)((TL + TR + BL + BR) / 4);

  if (anhSangTB < NGUONG_TOI) {

    if (!dangChoToi) {
      dangChoToi = true;
      batDauToi = now;
    }

    if (now - batDauToi >= THOI_GIAN_TOI) {
      cheDoNight = true;
    }
  }
  else if (anhSangTB >= NGUONG_SANG_LAI) {

    dangChoToi = false;
    cheDoNight = false;
  }
  else if (!cheDoNight) {

    dangChoToi = false;
  }

  if (cheDoNight)
    trangThai = 2;
  else if (anhSangTB < NGUONG_SANG_LAI)
    trangThai = 1;
  else
    trangThai = 0;
}

// ======================================
// 10. XAC NHAN HUONG NGANG
// ======================================

void xacNhanHuongNgang(int huongMoi,
                       unsigned long now) {

  // Khong co huong can quay:
  // dung ngay, tranh dao dong
  if (huongMoi == 0) {
    huongNgangDeXuat = 0;
    huongNgangXacNhan = 0;
    batDauHuongMoi = now;
    return;
  }

  // Khi huong de xuat thay doi,
  // bat dau dem 100ms
  if (huongMoi != huongNgangDeXuat) {

    huongNgangDeXuat = huongMoi;
    batDauHuongMoi = now;
  }

  // Chi xac nhan neu huong giu on dinh
  if (now - batDauHuongMoi >= CHONG_DAO_CHIEU) {
    huongNgangXacNhan = huongMoi;
  }
}

// ======================================
// 11. XU LY ANH SANG
// ======================================

void xuLyAnhSang(unsigned long now) {

  int tren = (int)((TL + TR) / 2);
  int duoi = (int)((BL + BR) / 2);

  int trai = (int)((TL + BL) / 2);
  int phai = (int)((TR + BR) / 2);

  lechDoc = tren - duoi;
  lechNgang = trai - phai;

  huongDoc = 0;
  buocDoc = 0;

  // ===== NIGHT: VE 120 DO =====
  if (cheDoNight) {

    int huongVeNgang = 0;

    if (gocNgang < GOC_MAC_DINH_NGANG)
      huongVeNgang = 1;
    else if (gocNgang > GOC_MAC_DINH_NGANG)
      huongVeNgang = -1;

    // Bo qua bo loc doi chieu khi ve goc goc
    huongNgangXacNhan = huongVeNgang;
    huongNgangDeXuat = huongVeNgang;
    batDauHuongMoi = now;

    if (gocDoc < GOC_MAC_DINH_DOC)
      huongDoc = 1;
    else if (gocDoc > GOC_MAC_DINH_DOC)
      huongDoc = -1;

    buocDoc = 1;
    return;
  }

  // ===== LOW: GIU NGUYEN =====
  if (trangThai == 1) {

    xacNhanHuongNgang(0, now);
    return;
  }

  // ===== TRUC DOC =====
  buocDoc = tinhBuocDoc(abs(lechDoc));

  if (buocDoc > 0) {

    if (lechDoc > 0)
      huongDoc = CHIEU_DOC;
    else
      huongDoc = -CHIEU_DOC;
  }

  // ===== TRUC NGANG =====
  int huongMoi = 0;

  if (lechNgang > NGUONG_CAN_BANG)
    huongMoi = -CHIEU_NGANG;
  else if (lechNgang < -NGUONG_CAN_BANG)
    huongMoi = CHIEU_NGANG;

  xacNhanHuongNgang(huongMoi, now);
}

// ======================================
// 12. CAP NHAT SERVO NGANG
// ======================================

void capNhatNgang(unsigned long now) {

  if (huongNgangXacNhan == 0)
    return;

  if (now - lastNgang < TOC_DO_NGANG)
    return;

  lastNgang = now;

  int gocMoi = constrain(
    gocNgang + huongNgangXacNhan,
    NGANG_MIN,
    NGANG_MAX
  );

  if (gocMoi != gocNgang) {

    gocNgang = gocMoi;
    servoNgang.write(gocNgang);
  }
}

// ======================================
// 13. CAP NHAT SERVO DOC
// ======================================

void capNhatDoc(unsigned long now) {

  if (huongDoc == 0 || buocDoc == 0)
    return;

  if (now - lastDocServo < TOC_DO_DOC)
    return;

  lastDocServo = now;

  int gocMoi = constrain(
    gocDoc + huongDoc * buocDoc,
    DOC_MIN,
    DOC_MAX
  );

  if (gocMoi != gocDoc) {

    gocDoc = gocMoi;
    servoDoc.write(gocDoc);
  }
}

// ======================================
// 14. HIEN THI LCD
// ======================================

void hienThiLCD(unsigned long now) {

  if (now - lastDoiTrang >= CHU_KY_DOI_LCD) {

    lastDoiTrang = now;
    trangLCD = !trangLCD;
  }

  char dong1[17];
  char dong2[17];

  if (trangLCD == 0) {

    const char* mode = "AUTO";

    if (trangThai == 1)
      mode = "LOW";

    if (trangThai == 2)
      mode = "NIGHT";

    snprintf(dong1, sizeof(dong1),
             "%-5s N:%03d",
             mode, gocNgang);

    snprintf(dong2, sizeof(dong2),
             "GOC DOC: %03d",
             gocDoc);
  }
  else {

    snprintf(dong1, sizeof(dong1),
             "TL:%04d TR:%04d",
             (int)TL, (int)TR);

    snprintf(dong2, sizeof(dong2),
             "BL:%04d BR:%04d",
             (int)BL, (int)BR);
  }

  char hang1[17];
  char hang2[17];

  snprintf(hang1, sizeof(hang1),
           "%-16s", dong1);

  snprintf(hang2, sizeof(hang2),
           "%-16s", dong2);

  lcd.setCursor(0, 0);
  lcd.print(hang1);

  lcd.setCursor(0, 1);
  lcd.print(hang2);
}

// ======================================
// 15. HIEN THI SERIAL
// ======================================

void hienThiSerial() {

  Serial.print("TL:");
  Serial.print((int)TL);

  Serial.print(" TR:");
  Serial.print((int)TR);

  Serial.print(" BL:");
  Serial.print((int)BL);

  Serial.print(" BR:");
  Serial.print((int)BR);

  Serial.print(" | T-D:");
  Serial.print(lechDoc);

  Serial.print(" | L-R:");
  Serial.print(lechNgang);

  Serial.print(" | NGANG:");
  Serial.print(gocNgang);

  Serial.print(" | DOC:");
  Serial.print(gocDoc);

  Serial.print(" | MODE:");

  if (trangThai == 2)
    Serial.println("NIGHT");
  else if (trangThai == 1)
    Serial.println("LOW");
  else
    Serial.println("AUTO");
}

// ======================================
// 16. TEST HAI SERVO
// ======================================

void diChuyenTest(int dichNgang, int dichDoc) {

  dichNgang = constrain(
    dichNgang, NGANG_MIN, NGANG_MAX
  );

  dichDoc = constrain(
    dichDoc, DOC_MIN, DOC_MAX
  );

  unsigned long mocNgang = millis();
  unsigned long mocDoc = millis();

  while (gocNgang != dichNgang ||
         gocDoc != dichDoc) {

    unsigned long now = millis();

    if (gocNgang != dichNgang &&
        now - mocNgang >= TOC_DO_NGANG) {

      mocNgang = now;

      gocNgang +=
        (gocNgang < dichNgang) ? 1 : -1;

      servoNgang.write(gocNgang);
    }

    if (gocDoc != dichDoc &&
        now - mocDoc >= TOC_DO_DOC) {

      mocDoc = now;

      gocDoc +=
        (gocDoc < dichDoc) ? 1 : -1;

      servoDoc.write(gocDoc);
    }
  }

  Serial.print("TEST N:");
  Serial.print(gocNgang);

  Serial.print(" D:");
  Serial.println(gocDoc);

  delay(1000);
}

void testServo() {

  Serial.println("=== TEST 2 SERVO ===");

  diChuyenTest(
    GOC_MAC_DINH_NGANG,
    GOC_MAC_DINH_DOC
  );

  diChuyenTest(NGANG_MIN, DOC_MIN);

  diChuyenTest(
    GOC_MAC_DINH_NGANG,
    GOC_MAC_DINH_DOC
  );

  diChuyenTest(NGANG_MAX, DOC_MAX);

  diChuyenTest(
    GOC_MAC_DINH_NGANG,
    GOC_MAC_DINH_DOC
  );

  huongNgangXacNhan = 0;
  huongNgangDeXuat = 0;
  huongDoc = 0;
  buocDoc = 0;

  unsigned long now = millis();

  lastLDR = now;
  lastNgang = now;
  lastDocServo = now;
  lastLCD = now;
  lastSerial = now;

  batDauHuongMoi = now;
  dangChoToi = false;
  cheDoNight = false;

  Serial.println("TEST HOAN THANH");
  Serial.println("TIEP TUC AUTO");
}

// ======================================
// 17. SETUP
// ======================================

void setup() {

  Serial.begin(9600);

  TL = analogRead(LDR_TL);
  TR = analogRead(LDR_TR);
  BL = analogRead(LDR_BL);
  BR = analogRead(LDR_BR);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("SOLAR TRACKER");

  lcd.setCursor(0, 1);
  lcd.print("SYSTEM START");

  servoNgang.attach(PIN_NGANG);
  servoDoc.attach(PIN_DOC);

  servoNgang.write(gocNgang);
  servoDoc.write(gocDoc);

  delay(1500);
  lcd.clear();

  Serial.println("=======================");
  Serial.println("SOLAR TRACKER 2 TRUC");
  Serial.println("4 LDR + 2 SERVO + LCD");
  Serial.println("=======================");

  Serial.println("GOC MAC DINH: 120");
  Serial.println("NGANG: 1 DO / 24MS");
  Serial.println("DOC: 1-3 DO / 20MS");
  Serial.println("CHONG DAO CHIEU: 100MS");
  Serial.println("GUI T DE TEST");
}

// ======================================
// 18. LOOP
// ======================================

void loop() {

  unsigned long now = millis();

  if (Serial.available() > 0) {

    char lenh = Serial.read();

    if (lenh == 'T' || lenh == 't') {
      testServo();
      return;
    }
  }

  if (now - lastLDR >= CHU_KY_LDR) {

    lastLDR = now;

    docLDR();
    kiemTraAnhSang(now);
    xuLyAnhSang(now);
  }

  capNhatNgang(now);
  capNhatDoc(now);

  if (now - lastLCD >= CHU_KY_LCD) {

    lastLCD = now;
    hienThiLCD(now);
  }

  if (now - lastSerial >= CHU_KY_SERIAL) {

    lastSerial = now;
    hienThiSerial();
  }
}
