// =============================================================
// Bedside-Controlled "Door Guard" Alarm
// (Pushbutton + Photosensor + 2-Leg SW-520 + Push-Pull Alert Siren)
// =============================================================
// Hardware:
// - Pushbutton                             -> Pin 7  (to GND, no resistor needed)
// - 2-Leg SW-520 Tilt/Vibration Sensor     -> Pin 3  (to GND, no resistor needed)
// - Photoresistor (LDR) + 10k Ohm resistor -> Pin A0 (voltage divider)
// - Red LED (+ 220 Ohm resistor)           -> Pin 9  (to GND)
// - Passive Buzzer (+)                     -> Pin 12
// - Passive Buzzer (-)                     -> Pin 11 (push-pull for 2x volume)
// =============================================================

// --- Pin Definitions ---
const int BUTTON_PIN     = 7;
const int TILT_PIN       = 3;
const int LDR_PIN        = A0;
const int LED_PIN        = 9;
const int BUZZER_PIN_A   = 12; // Buzzer (+) leg
const int BUZZER_PIN_B   = 11; // Buzzer (-) leg (opposite phase for 2x voltage)

// --- Settings ---
const int LIGHT_THRESHOLD   = 750;  // Adjust if your room is very bright
const int ARM_DELAY_SECONDS = 10;   // 10-second countdown to get into bed
const int ALERT_FREQ_HZ     = 1600; // Exact 10-9
 countdown pitch (loudest resonant tone)

// --- System States ---
enum SystemState {
  DISARMED,
  ARMED,
  ALARM_TRIGGERED
};

SystemState currentState = DISARMED;

// --- Interrupt Flag for 2-Leg SW-520 ---
volatile bool vibrationDetected = false;

// --- Button Debounce Variables ---
int lastButtonReading = HIGH;
int stableButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// --- Timing Variables ---
unsigned long previousAlarmMillis = 0;
int alarmBurstCount = 0;
const unsigned long sirenOnMs       = 160; // Loud blast duration (ms)
const unsigned long sirenGapMs      = 60;  // Short gap between blasts (ms)
const unsigned long sirenPauseMs    = 200; // Brief pause after 3 blasts (ms)

unsigned long lastLdrCheckTime = 0;
unsigned long lastLdrToggleTime = 0;
const long ldrCooldown = 2500; // Prevents double-triggering on one flash

unsigned long lastPrintTime = 0;

// Push-pull square-wave beep for countdown & confirmation tones (2x louder)
void beep(int freq, int durationMs) {
  long halfPeriodUs = 500000L / freq;
  long cycles = ((long)freq * durationMs) / 1000L;
  for (long i = 0; i < cycles; i++) {
    digitalWrite(BUZZER_PIN_A, HIGH);
    digitalWrite(BUZZER_PIN_B, LOW);
    delayMicroseconds(halfPeriodUs);
    digitalWrite(BUZZER_PIN_A, LOW);
    digitalWrite(BUZZER_PIN_B, HIGH);
    delayMicroseconds(halfPeriodUs);
  }
  // Rest both pins LOW so no current flows when idle
  digitalWrite(BUZZER_PIN_A, LOW);
  digitalWrite(BUZZER_PIN_B, LOW);
}

// Full-volume push-pull alert blast (checks button every 25 cycles so
// the 1600 Hz pitch stays 100% pure and maximum volume)
bool alarmBeep(int freq, int durationMs) {
  long halfPeriodUs = 500000L / freq;
  long cycles = ((long)freq * durationMs) / 1000L;
  for (long i = 0; i < cycles; i++) {
    if ((i % 25 == 0) && (digitalRead(BUTTON_PIN) == LOW)) {
      silenceBuzzer();
      return false; // Button pressed -> abort immediately to disarm
    }
    digitalWrite(BUZZER_PIN_A, HIGH);
    digitalWrite(BUZZER_PIN_B, LOW);
    delayMicroseconds(halfPeriodUs);
    digitalWrite(BUZZER_PIN_A, LOW);
    digitalWrite(BUZZER_PIN_B, HIGH);
    delayMicroseconds(halfPeriodUs);
  }
  silenceBuzzer();
  return true;
}

void silenceBuzzer() {
  digitalWrite(BUZZER_PIN_A, LOW);
  digitalWrite(BUZZER_PIN_B, LOW);
}

// Interrupt Service Routine (runs immediately on any Pin 3 state change)
void onVibrationDetected() {
  vibrationDetected = true;
}

void setup() {
  Serial.begin(9600);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(TILT_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN_A, OUTPUT);
  pinMode(BUZZER_PIN_B, OUTPUT);
  silenceBuzzer();

  // Attach hardware interrupt on Pin 3 for the 2-leg SW-520 (catches quick taps)
  attachInterrupt(digitalPinToInterrupt(TILT_PIN), onVibrationDetected, CHANGE);

  // Quick startup chirp to confirm loud push-pull buzzer is working
  beep(1600, 120);

  Serial.println("=== Door Guard v10 (Loudest 1600 Hz Alert Mode) Ready ===");
  Serial.println("Press Pushbutton (Pin 7) OR flash light on LDR (A0) to ARM/DISARM.");
}

void loop() {
  // 1. Check Pushbutton (Pin 7) with debounce (triggers on press: HIGH -> LOW)
  int reading = digitalRead(BUTTON_PIN);
  if (reading != lastButtonReading) {
    lastDebounceTime = millis();
  }
  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading != stableButtonState) {
      stableButtonState = reading;
      if (stableButtonState == LOW) {
        Serial.println("Pushbutton pressed!");
        handleArmToggle();
      }
    }
  }
  lastButtonReading = reading;

  // 2. Check Photosensor / LDR (Pin A0) every 100ms for flashlight toggle
  if (millis() - lastLdrCheckTime >= 100) {
    lastLdrCheckTime = millis();
    int lightLevel = analogRead(LDR_PIN);

    // Print light level every 1000ms while disarmed for easy calibration
    if (currentState == DISARMED && millis() - lastPrintTime >= 1000) {
      lastPrintTime = millis();
      Serial.print("LDR Reading: ");
      Serial.println(lightLevel);
    }

    if (lightLevel >= LIGHT_THRESHOLD && (millis() - lastLdrToggleTime >= ldrCooldown)) {
      lastLdrToggleTime = millis();
      Serial.println("Light flash detected!");
      handleArmToggle();
    }
  }

  // 3. Check the 2-leg SW-520 interrupt flag while Armed
  if (currentState == ARMED) {
    if (vibrationDetected) {
      vibrationDetected = false;
      triggerAlarm();
    }
  }

  // 4. Run loudest 1600 Hz (10-9 countdown sound) in an urgent triple-blast alert rhythm
  if (currentState == ALARM_TRIGGERED) {
    unsigned long currentMillis = millis();
    unsigned long requiredWait = (alarmBurstCount >= 3) ? sirenPauseMs : sirenGapMs;

    if (currentMillis - previousAlarmMillis >= requiredWait) {
      if (alarmBurstCount >= 3) {
        alarmBurstCount = 0;
      }

      digitalWrite(LED_PIN, HIGH);
      bool completed = alarmBeep(ALERT_FREQ_HZ, sirenOnMs);
      digitalWrite(LED_PIN, LOW);

      alarmBurstCount++;
      previousAlarmMillis = millis();

      if (!completed) {
        Serial.println("Pushbutton pressed!");
        handleArmToggle();
      }
    }
  }
}

void handleArmToggle() {
  if (currentState == DISARMED) {
    Serial.print("Arming in ");
    Serial.print(ARM_DELAY_SECONDS);
    Serial.println(" seconds...");

    // 10-second countdown using LED blinks + beeps + Serial Monitor printout
    for (int i = ARM_DELAY_SECONDS; i > 0; i--) {
      Serial.print(i);
      Serial.println("...");

      digitalWrite(LED_PIN, HIGH);
      int beepFreq = (i <= 3) ? 2400 : 1600;
      beep(beepFreq, 120);
      delay(80);
      digitalWrite(LED_PIN, LOW);
      delay(800);
    }

    digitalWrite(LED_PIN, HIGH); // Solid LED = Armed
    beep(1600, 220);
    delay(50); // Let door vibrations settle

    // Clear any vibrations that occurred before/during arming
    noInterrupts();
    vibrationDetected = false;
    interrupts();

    currentState = ARMED;
    lastLdrToggleTime = millis();
    Serial.println("SYSTEM ARMED");
  }
  else {
    // Disarm from ARMED or ALARM_TRIGGERED
    currentState = DISARMED;
    silenceBuzzer();
    digitalWrite(LED_PIN, LOW);
    alarmBurstCount = 0;

    noInterrupts();
    vibrationDetected = false;
    interrupts();

    beep(1400, 100);
    delay(50);
    beep(900, 150);
    lastLdrToggleTime = millis();
    Serial.println("SYSTEM DISARMED");
  }
}

void triggerAlarm() {
  currentState = ALARM_TRIGGERED;
  alarmBurstCount = 0;
  previousAlarmMillis = millis() - sirenPauseMs; // Fire first blast immediately
  Serial.println("!! ALARM TRIGGERED !!");
}
