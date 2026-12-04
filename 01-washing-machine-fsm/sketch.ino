#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pin Definitions
#define PIN_DOOR_INT    2   // Hardware Interrupt INT0
#define PIN_BTN_START   3
#define PIN_BTN_WATER   4

#define PIN_VALVE       8   // Blue LED
#define PIN_WASH_MOTOR  9   // Green LED
#define PIN_SPIN_MOTOR  10  // Red LED
#define PIN_BUZZER      11

// Washing Machine States (FSM)
typedef enum {
  STATE_IDLE,
  STATE_FILL,
  STATE_WASH,
  STATE_RINSE,
  STATE_SPIN,
  STATE_DOOR_PAUSE,
  STATE_DONE
} MachineState_t;

volatile bool doorOpenFlag = false;
volatile MachineState_t currentState = STATE_IDLE;
volatile MachineState_t savedState = STATE_IDLE;

LiquidCrystal_I2C lcd(0x27, 16, 2);

unsigned long previousMillis = 0;
int remainingSeconds = 0;
int lastDisplayedState = -1;
bool lastDoorState = false;

// Hardware Interrupt Service Routine (ISR)
void doorSafetyISR() {
  if (digitalRead(PIN_DOOR_INT) == HIGH) {
    // Cut all loads immediately
    digitalWrite(PIN_VALVE, LOW);
    digitalWrite(PIN_WASH_MOTOR, LOW);
    digitalWrite(PIN_SPIN_MOTOR, LOW);

    if (currentState != STATE_IDLE && currentState != STATE_DOOR_PAUSE && currentState != STATE_DONE) {
      savedState = currentState;
      currentState = STATE_DOOR_PAUSE;
    }
    doorOpenFlag = true;
  } else {
    doorOpenFlag = false;
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_DOOR_INT, INPUT_PULLUP);
  pinMode(PIN_BTN_START, INPUT_PULLUP);
  pinMode(PIN_BTN_WATER, INPUT_PULLUP);

  pinMode(PIN_VALVE, OUTPUT);
  pinMode(PIN_WASH_MOTOR, OUTPUT);
  pinMode(PIN_SPIN_MOTOR, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  lcd.init();
  lcd.backlight();

  attachInterrupt(digitalPinToInterrupt(PIN_DOOR_INT), doorSafetyISR, CHANGE);

  doorOpenFlag = (digitalRead(PIN_DOOR_INT) == HIGH);
  lastDoorState = doorOpenFlag;
}

void loop() {
  unsigned long currentMillis = millis();

  // Detect any state change (including from Interrupt!) and update LCD + Buzzer + LEDs
  if ((int)currentState != lastDisplayedState) {
    lastDisplayedState = (int)currentState;
    updateOutputs();
  }

  // Update LCD immediately if door switch is toggled while in IDLE
  if (currentState == STATE_IDLE && doorOpenFlag != lastDoorState) {
    lastDoorState = doorOpenFlag;
    updateLCD();
  }

  // 1-Second Non-Blocking Tick
  bool oneSecondTick = false;
  if (currentMillis - previousMillis >= 1000) {
    previousMillis = currentMillis;
    oneSecondTick = true;
  }

  // Finite State Machine (FSM)
  switch (currentState) {
    case STATE_IDLE:
      if (digitalRead(PIN_BTN_START) == LOW && !doorOpenFlag) {
        delay(200);
        currentState = STATE_FILL;
      }
      break;

    case STATE_FILL:
      if (digitalRead(PIN_BTN_WATER) == LOW) {
        delay(200);
        remainingSeconds = 10;
        currentState = STATE_WASH;
      }
      break;

    case STATE_WASH:
      if (oneSecondTick) {
        remainingSeconds--;
        updateLCD();
        if (remainingSeconds <= 0) {
          remainingSeconds = 6;
          currentState = STATE_RINSE;
        }
      }
      break;

    case STATE_RINSE:
      if (oneSecondTick) {
        remainingSeconds--;
        updateLCD();
        if (remainingSeconds <= 0) {
          remainingSeconds = 5;
          currentState = STATE_SPIN;
        }
      }
      break;

    case STATE_SPIN:
      if (oneSecondTick) {
        remainingSeconds--;
        updateLCD();
        if (remainingSeconds <= 0) {
          currentState = STATE_DONE;
        }
      }
      break;

    case STATE_DOOR_PAUSE:
      if (!doorOpenFlag && digitalRead(PIN_BTN_START) == LOW) {
        delay(200);
        currentState = savedState;
      }
      break;

    case STATE_DONE:
      tone(PIN_BUZZER, 1000, 500);
      delay(1500);
      currentState = STATE_IDLE;
      break;
  }
}

void updateOutputs() {
  digitalWrite(PIN_VALVE,      (currentState == STATE_FILL) ? HIGH : LOW);
  digitalWrite(PIN_WASH_MOTOR, (currentState == STATE_WASH || currentState == STATE_RINSE) ? HIGH : LOW);
  digitalWrite(PIN_SPIN_MOTOR, (currentState == STATE_SPIN) ? HIGH : LOW);

  if (currentState == STATE_DOOR_PAUSE) {
    Serial.println("ALERT: Door Opened! Motor Stopped.");
    tone(PIN_BUZZER, 2000, 400);
  }
  updateLCD();
}

void updateLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);

  switch (currentState) {
    case STATE_IDLE:
      lcd.print(doorOpenFlag ? "CLOSE DOOR FIRST" : "READY: PRESS START");
      break;
    case STATE_FILL:
      lcd.print("STATE: FILLING");
      lcd.setCursor(0, 1);
      lcd.print("Press Water Btn");
      break;
    case STATE_WASH:
      lcd.print("STATE: WASHING");
      lcd.setCursor(0, 1);
      lcd.print("Time Left: ");
      lcd.print(remainingSeconds);
      lcd.print("s");
      break;
    case STATE_RINSE:
      lcd.print("STATE: RINSING");
      lcd.setCursor(0, 1);
      lcd.print("Time Left: ");
      lcd.print(remainingSeconds);
      lcd.print("s");
      break;
    case STATE_SPIN:
      lcd.print("STATE: SPINNING");
      lcd.setCursor(0, 1);
      lcd.print("Time Left: ");
      lcd.print(remainingSeconds);
      lcd.print("s");
      break;
    case STATE_DOOR_PAUSE:
      lcd.print("PAUSED: DOOR OPEN");
      lcd.setCursor(0, 1);
      lcd.print("Close & Hit Start");
      break;
    case STATE_DONE:
      lcd.print("WASH COMPLETE!");
      break;
  }
}
