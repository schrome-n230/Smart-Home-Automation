#include <Arduino.h>
#include <Servo.h>

// ===================== PIN MAP =====================
#define RED_LED        D1
#define GREEN_LED      D2

#define DOORBELL_BTN   D3
#define SERVO_PIN      D4

#define BUZZER_PIN     D5
#define PIR_PIN        D6

#define SECURITY_BTN   D7

// ===================== SETTINGS =====================
const unsigned long DEBOUNCE_MS = 80;

// Motion alarm pattern
const unsigned long BEEP_INTERVAL_MS = 200;   // beep/blink speed
const unsigned long ALARM_DURATION_MS = 6000; // how long alarm runs after motion

const int SERVO_CLOSED = 10;
const int SERVO_OPEN   = 90;
const unsigned long DOOR_OPEN_MS = 1200;

// ===================== GLOBALS =====================
Servo doorServo;

bool securityMode = false;

unsigned long lastDoorDebounce = 0;
unsigned long lastSecDebounce  = 0;

bool lastDoorRead = HIGH;
bool lastSecRead  = HIGH;

bool alarmActive = false;
unsigned long alarmStart = 0;
unsigned long lastBeepToggle = 0;
bool beepState = false;

// ===================== HELPERS =====================
bool pressedEdge(int pin, bool &lastRead, unsigned long &lastChangeMs) {
  bool now = digitalRead(pin);
  if (now != lastRead) {
    lastRead = now;
    lastChangeMs = millis();
  }
  if ((millis() - lastChangeMs) > DEBOUNCE_MS && now == LOW) {
    while (digitalRead(pin) == LOW) delay(5); // wait for release
    return true;
  }
  return false;
}

void buzzer(bool on) {
  digitalWrite(BUZZER_PIN, on ? HIGH : LOW);
}

void setRed(bool on) {
  digitalWrite(RED_LED, on ? HIGH : LOW);
}

void startAlarm() {
  alarmActive = true;
  alarmStart = millis();
  lastBeepToggle = 0;
  beepState = false;
  Serial.println("PIR MOTION -> ALARM START");
}

void stopAlarm() {
  alarmActive = false;
  buzzer(false);
  setRed(false);
  Serial.println("ALARM STOP");
}

void handleAlarmPattern() {
  if (!alarmActive) return;

  // stop after duration
  if (millis() - alarmStart >= ALARM_DURATION_MS) {
    stopAlarm();
    return;
  }

  // blink + beep pattern
  if (millis() - lastBeepToggle >= BEEP_INTERVAL_MS) {
    lastBeepToggle = millis();
    beepState = !beepState;
    buzzer(beepState);
    setRed(beepState);
  }
}

void openDoor() {
  Serial.println("Doorbell -> Door open");
  buzzer(true); delay(120); buzzer(false);

  doorServo.write(SERVO_OPEN);
  delay(DOOR_OPEN_MS);
  doorServo.write(SERVO_CLOSED);

  Serial.println("Doorbell -> Door closed");
}

// ===================== SETUP =====================
void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(PIR_PIN, INPUT);

  pinMode(DOORBELL_BTN, INPUT_PULLUP);
  pinMode(SECURITY_BTN, INPUT_PULLUP);

  doorServo.attach(SERVO_PIN);
  doorServo.write(SERVO_CLOSED);

  setRed(false);
  buzzer(false);
  digitalWrite(GREEN_LED, HIGH);

  Serial.println("System booted.");
  Serial.println("Wait 30-60s for PIR warm-up.");
}

// ===================== LOOP =====================
void loop() {
  // Toggle security mode with D7 button
  if (pressedEdge(SECURITY_BTN, lastSecRead, lastSecDebounce)) {
    securityMode = !securityMode;
    Serial.print("Security Mode: ");
    Serial.println(securityMode ? "ON" : "OFF");

    // feedback beep
    buzzer(true); delay(70); buzzer(false);
    if (!securityMode) stopAlarm();
  }

  // Doorbell button (D3)
  if (pressedEdge(DOORBELL_BTN, lastDoorRead, lastDoorDebounce)) {
    openDoor();
  }

  // PIR logic (only when security ON)
  if (securityMode) {
    if (digitalRead(PIR_PIN) == HIGH && !alarmActive) {
      startAlarm();
    }
  }

  // Run alarm pattern
  handleAlarmPattern();

  // Optional: print PIR state sometimes
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 800) {
    lastPrint = millis();
    Serial.print("PIR=");
    Serial.print(digitalRead(PIR_PIN));
    Serial.print(" | Security=");
    Serial.println(securityMode ? "ON" : "OFF");
  }

  delay(5);
}