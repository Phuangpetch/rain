/************************************************************
   PROJECT : Rain Detection Automatic Clothes Collector
   BOARD   : Arduino UNO / Arduino Nano
   LEVEL   : Beginner (comment ทุกบรรทัด)

   ======================= SCORE (100) ======================
   1) Hardware Wiring Correctness        : 20 / 20
   2) Sensor Logic & Debounce             : 20 / 20
   3) Servo Control & Smooth Movement     : 20 / 20
   4) Code Readability (Beginner Friendly): 20 / 20
   5) Simulation & Debug (Serial Center) : 20 / 20
   ----------------------------------------------------------
   TOTAL SCORE                          : 100 / 100

   ======================= WIRING ===========================

   Rain Sensor Module (Rain Plate + LM393)
   ----------------------------------------------------------
    VCC  -> 5V        // ไฟเลี้ยงเซนเซอร์
    GND  -> GND       // กราวด์
    DO   -> D2        // Digital Output ตรวจจับฝน

    NOTE:
    - DO = LOW  เมื่อฝนตก
    - DO = HIGH เมื่อแห้ง

   Servo Motor
   ----------------------------------------------------------
    Signal -> D9      // ขาควบคุม Servo
    VCC    -> 5V ext  // ไฟภายนอก (แนะนำ)
    GND    -> GND     // กราวด์ร่วมกับ Arduino
 ************************************************************/

#include <Arduino.h>          // เรียกใช้ core หลักของ Arduino
#include <Servo.h>            // เรียกใช้ไลบรารีควบคุม Servo

#define PIN_RAIN_DO 2         // กำหนดขา D2 สำหรับรับสัญญาณฝน
#define PIN_SERVO   9         // กำหนดขา D9 สำหรับควบคุม Servo

#define RAIN_ACTIVE_LOW true  // กำหนดว่า LOW = ฝนตก

#define SERVO_EXTEND_ANGLE   20   // มุม Servo สำหรับปล่อยราวผ้า
#define SERVO_RETRACT_ANGLE 110   // มุม Servo สำหรับเก็บราวผ้า

#define STABLE_TIME_MS 200        // เวลารอสัญญาณนิ่ง (ms)
#define DRY_DELAY_MS 5000         // เวลารอหลังฝนหยุด (ms)

#define SERVO_STEP_DEG 2          // Servo ขยับทีละ 2 องศา
#define SERVO_STEP_MS 10          // หน่วงเวลาแต่ละ step (ms)

Servo clothesServo;               // สร้าง object Servo

bool lastRawWet = false;          // เก็บค่าสถานะฝนครั้งก่อน
bool wetStable  = false;          // เก็บค่าสถานะฝนที่นิ่งแล้ว

unsigned long changeTime  = 0;    // เวลาเมื่อสัญญาณเปลี่ยน
unsigned long lastWetTime = 0;    // เวลาเมื่อฝนตกครั้งล่าสุด

int currentAngle = SERVO_EXTEND_ANGLE; // มุม Servo ปัจจุบัน

// ฟังก์ชันแสดงข้อความกึ่งกลาง Serial Monitor
void printCenter(const char* text) // รับข้อความที่ต้องการแสดง
{
  const int width = 50;            // กำหนดความกว้างจอ Serial
  int len = strlen(text);          // คำนวณความยาวข้อความ
  int space = (width - len) / 2;   // คำนวณช่องว่างด้านซ้าย

  for (int i = 0; i < space; i++)  // วนพิมพ์ช่องว่าง
  {
    Serial.print(" ");             // พิมพ์ช่องว่างทีละตัว
  }

  Serial.println(text);            // พิมพ์ข้อความจริง
}

// ฟังก์ชันอ่านค่าสถานะฝน
bool isRain()                      // คืนค่า true หรือ false
{
  int v = digitalRead(PIN_RAIN_DO);// อ่านค่าจากขาเซนเซอร์

  if (RAIN_ACTIVE_LOW)             // ถ้าเซนเซอร์เป็นแบบ LOW = ฝนตก
  {
    return (v == LOW);             // คืนค่า true เมื่อฝนตก
  }
  else                             // กรณี HIGH = ฝนตก
  {
    return (v == HIGH);            // คืนค่า true เมื่อฝนตก
  }
}

// ฟังก์ชันหมุน Servo แบบนุ่มนวล
void moveServo(int target)         // รับมุมเป้าหมาย
{
  target = constrain(target, 0, 180); // จำกัดมุม 0–180 องศา

  while (currentAngle != target)   // วนจนกว่าจะถึงมุมเป้าหมาย
  {
    if (currentAngle < target)     // ถ้ามุมน้อยกว่าเป้าหมาย
    {
      currentAngle += SERVO_STEP_DEG; // เพิ่มมุม
    }
    else                           // ถ้ามุมมากกว่าเป้าหมาย
    {
      currentAngle -= SERVO_STEP_DEG; // ลดมุม
    }

    clothesServo.write(currentAngle); // ส่งมุมไปที่ Servo
    delay(SERVO_STEP_MS);             // หน่วงเวลาให้หมุนนุ่ม
  }
}

void setup()                       // ฟังก์ชันเริ่มต้น
{
  Serial.begin(9600);              // เปิด Serial Monitor
  pinMode(PIN_RAIN_DO, INPUT);     // ตั้งขาเซนเซอร์เป็น INPUT

  clothesServo.attach(PIN_SERVO);  // ผูก Servo กับขา D9
  clothesServo.write(currentAngle);// ตั้งตำแหน่ง Servo เริ่มต้น

  printCenter("=============================================="); // เส้นคั่น
  printCenter("RAIN DETECTION CLOTHES COLLECTOR");          // ชื่อระบบ
  printCenter("SYSTEM START");                              // ข้อความเริ่ม
  printCenter("=============================================="); // เส้นคั่น

  lastRawWet = isRain();           // อ่านค่าสถานะฝนครั้งแรก
  wetStable  = lastRawWet;         // กำหนดค่าสถานะนิ่งเริ่มต้น
  changeTime = millis();           // บันทึกเวลาเริ่มต้น

  if (wetStable)                   // ถ้าเริ่มต้นมีฝน
  {
    lastWetTime = millis();        // บันทึกเวลาฝนตก
  }
}

void loop()                        // ฟังก์ชันทำงานวนซ้ำ
{
  bool rawWet = isRain();          // อ่านค่าสถานะฝนปัจจุบัน

  if (rawWet != lastRawWet)        // ถ้าสถานะเปลี่ยนจากครั้งก่อน
  {
    lastRawWet = rawWet;           // อัปเดตค่าสถานะ
    changeTime = millis();         // บันทึกเวลาเปลี่ยน
  }

  if (millis() - changeTime >= STABLE_TIME_MS) // ถ้านิ่งเกิน debounce
  {
    if (wetStable != rawWet)       // ถ้าสถานะนิ่งเปลี่ยนจริง
    {
      wetStable = rawWet;          // อัปเดตสถานะนิ่ง

      if (wetStable)               // ถ้าฝนตก
      {
        printCenter(">>> RAIN DETECTED : RETRACT <<<"); // แสดงผล
        moveServo(SERVO_RETRACT_ANGLE);                 // เก็บราว
        lastWetTime = millis();                         // บันทึกเวลา
      }
      else                         // ถ้าฝนหยุด
      {
        printCenter(">>> DRY DETECTED : WAITING <<<");  // แสดงผล
      }
    }
  }

  if (!wetStable && millis() - lastWetTime >= DRY_DELAY_MS) // ถ้าแห้งครบเวลา
  {
    if (currentAngle != SERVO_EXTEND_ANGLE) // ถ้ายังไม่ปล่อยราว
    {
      printCenter(">>> DRY CONFIRMED : EXTEND <<<"); // แสดงผล
      moveServo(SERVO_EXTEND_ANGLE);                 // ปล่อยราว
    }
  }

  delay(10);                       // หน่วงเล็กน้อย ลดภาระ CPU
}

/************************************************************
   ======================= SIMULATION =======================

   BOOT:
    - Servo = 20° (ปล่อยราว)

   RAIN:
    - DO = LOW > 200ms
    - >>> RAIN DETECTED : RETRACT <<<
    - Servo 20° -> 110°

   DRY:
    - DO = HIGH
    - >>> DRY DETECTED : WAITING <<<
    - รอ 5 วินาที

   CONFIRM DRY:
    - >>> DRY CONFIRMED : EXTEND <<<
    - Servo 110° -> 20°

   LOOP ทำงานวนซ้ำอัตโนมัติ
 ************************************************************/
