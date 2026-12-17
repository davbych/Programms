#include <Arduino.h>
#include <Servo.h>
#include <Stepper.h>
#include <Wire.h>
#include <VL53L1X.h>

// ================= РЕЖИМ =================
const bool TEST_MODE = true;  // true — цикл стартует сам по таймеру (плата одна)
                              // false — ждёт реальный сигнал с предыдущей платы на D12

// ================= ПИНЫ =================
const int PIN_SERVO   = 9;    // серва (крышка)
const int PIN_LED_IN  = 3;    // светодиод «сигнал ПРИШЁЛ»
const int PIN_LED_OUT = 4;    // светодиод «сигнал УШЁЛ»
const int PIN_SIG_IN  = 12;   // вход сигнала от предыдущей платы
const int PIN_SIG_OUT = 11;   // выход сигнала на следующую плату
// VL53L1X: VIN -> 5V, GND -> GND, SDA -> A4, SCL -> A5

// ================= СЕРВО =================
const int SERVO_OPEN  = 90;
const int SERVO_CLOSE = 0;
const int LID_STEP_MS = 15;   // пауза между шагами крышки (скорость хода)

// ============ ШАГОВИК 28BYJ-48 + ULN2003 ============
Stepper st(2048, 5, 6, 7, 8); // IN1..IN4 -> D5..D8
const int RPM = 10;
const int DIR = 1;            // 1 или -1 (под спираль)
const int STEPS_PER_TICK = 16;

// ================= ДАТЧИК =================
VL53L1X sensor;
const int NEEDLE_THRESHOLD_MM = 40;  // ближе этого = игла в зоне

// ================= ТАЙМИНГИ =================
const unsigned long START_DELAY_MS   = 3000;
const unsigned long LID_OPEN_MS      = 1000;
const unsigned long NEEDLE_SETTLE_MS = 1500;
const unsigned long LID_CLOSE_MS     = 1000;
const unsigned long SPIN_TIMEOUT_MS  = 60000;
const unsigned long CYCLE_PAUSE_MS   = 5000;
const unsigned long LED_BLINK_MS     = 200;  // длительность мигания светодиода
const unsigned long SIGNAL_PULSE_MS  = 200;  // длительность импульса на следующую плату

// ================= АВТОМАТ =================
enum State { WAIT_START, OPENING, PLACING, SPINNING, CLOSING, DONE };
State state = WAIT_START;
unsigned long tState = 0;
int lidAngle = SERVO_CLOSE;   // текущий угол крышки

void setState(State n) { state = n; tState = millis(); }
void motorOff() { for (int p = 5; p <= 8; p++) digitalWrite(p, LOW); }

Servo s;

// плавный ход крышки: по 1 градусу за шаг
void moveLidSmooth(int from, int to) {
  int dir = (to > from) ? 1 : -1;
  for (int a = from; a != to; a += dir) {
    s.write(a);
    delay(LID_STEP_MS);
  }
  s.write(to);
  lidAngle = to;
}

// одно мигание светодиода
void blinkLed(int pin) {
  digitalWrite(pin, HIGH);
  delay(LED_BLINK_MS);
  digitalWrite(pin, LOW);
}

bool needleDetected() {
  sensor.read();
  return (sensor.ranging_data.range_status == 0
          && sensor.ranging_data.range_mm < NEEDLE_THRESHOLD_MM);
}


void startCycle() {
  Serial.println("[1] Signal IN -> open lid");
  blinkLed(PIN_LED_IN);              // первый светодиод мигнул: сигнал пришёл
  digitalWrite(LED_BUILTIN, HIGH);
  moveLidSmooth(lidAngle, SERVO_OPEN);
  setState(OPENING);
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(PIN_LED_IN,  OUTPUT);
  pinMode(PIN_LED_OUT, OUTPUT);
  pinMode(PIN_SIG_IN,  INPUT);
  pinMode(PIN_SIG_OUT, OUTPUT);
  digitalWrite(PIN_SIG_OUT, LOW);
  for (int p = 5; p <= 8; p++) pinMode(p, OUTPUT);
  motorOff();
  st.setSpeed(RPM);

  Wire.begin();
  Wire.setClock(400000);
  sensor.setTimeout(500);
  if (!sensor.init()) {
    Serial.println("VL53L1X not found!");
    while (1) { delay(100); digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN)); }
  }
  sensor.setDistanceMode(VL53L1X::Long);
  sensor.setMeasurementTimingBudget(50000);
  sensor.startContinuous(50);

  s.attach(PIN_SERVO);
  s.write(SERVO_CLOSE);

  Serial.begin(9600);
  Serial.println(TEST_MODE ? "TEST mode: cycle runs by timer"
                           : "NORMAL mode: waiting for signal on D12");
  setState(WAIT_START);
}

void loop() {
  unsigned long now = millis();

  switch (state) {

    case WAIT_START:
      if (TEST_MODE) {
        if (now - tState >= START_DELAY_MS) startCycle();
      } else {
        if (digitalRead(PIN_SIG_IN) == HIGH) startCycle();
      }
      break;

    case OPENING:
      if (now - tState >= LID_OPEN_MS) {
        Serial.println("[2] Needle placed");
        setState(PLACING);
      }
      break;

    case PLACING:
      if (now - tState >= NEEDLE_SETTLE_MS) {
        Serial.println("[3] Spinning");
        setState(SPINNING);
      }
      break;

    case SPINNING:
      st.step(STEPS_PER_TICK * DIR);
      if (needleDetected()) {
        motorOff();
        Serial.println("[4] Needle at center! Close lid");
        moveLidSmooth(lidAngle, SERVO_CLOSE);
        setState(CLOSING);
      } else if (now - tState >= SPIN_TIMEOUT_MS) {
        motorOff();
        Serial.println("[4] TIMEOUT");
        moveLidSmooth(lidAngle, SERVO_CLOSE);
        setState(CLOSING);
      }
      break;

    case CLOSING:
      if (now - tState >= LID_CLOSE_MS) {
        Serial.println("[5] Signal OUT -> next board");
        digitalWrite(PIN_SIG_OUT, HIGH);   // импульс следующей плате
        delay(SIGNAL_PULSE_MS);
        digitalWrite(PIN_SIG_OUT, LOW);
        blinkLed(PIN_LED_OUT);             // второй светодиод мигнул: сигнал ушёл
        digitalWrite(LED_BUILTIN, LOW);
        setState(DONE);
      }
      break;

    case DONE:
      if (now - tState >= CYCLE_PAUSE_MS) {
        Serial.println("[6] Restart cycle");
        setState(WAIT_START);
      }
      break;
  }
}