// This sketch reads an NTC thermistor using an ESP32's ADC and converts the reading to temperature in Celsius.
// This code is specifically configured to work with the default settings of the wokwi-ntc-temperature-sensor.
// The circuit is a voltage divider where the NTC thermistor is connected between 3.3V and the signal pin,
// and a 10k ohm resistor is connected between the signal pin and ground. This is a "pull-down" configuration.
// Connect the NTC sensor module's signal pin to GPIO34.

#include <Arduino.h>

// --- NTC thermistor constants ---
#define B_COEFFICIENT 3950.0
#define R_NOMINAL 10000.0
#define T_NOMINAL 298.15 // 25°C in Kelvin
#define R_RESISTOR 10000.0
#define ADC_RESOLUTION 4096.0

// --- Pin definitions ---
#define ADC_PIN 34
#define LED_PIN 13
#define BUZZER_PIN 22

// --- Heater control variable ---
bool heaterOn = false;

// --- Temperature state enumeration ---
enum TempState {
  IDLE,
  HEATING,
  STABILIZING,
  TARGET_REACHED,
  OVERHEAT
};

TempState currentState = IDLE;

// --- Function to update state based on temperature ---
void updateState(float temp) {
  if (temp < 15.0) {
    currentState = OVERHEAT;
    heaterOn = false; // Can heat if too cold
  } 
  else if (temp >= 15.0 && temp < 25.0) {
    currentState = TARGET_REACHED;
    heaterOn = true;
  } 
  else if (temp >= 25.0 && temp < 50.0) {
    currentState = STABILIZING;
    heaterOn = true;
  } 
  else if (temp >= 50.0 && temp < 75.0) {
    currentState = HEATING;
    heaterOn = true;
  } 
  else if (temp >= 75.0) {
    currentState = IDLE;
    heaterOn = true; // Auto shutdown
  }
}

// --- Function to display state as text ---
String stateToString(TempState state) {
  switch (state) {
    case IDLE: return "Idle";
    case HEATING: return "Heating";
    case STABILIZING: return "Stabilizing";
    case TARGET_REACHED: return "Target Reached";
    case OVERHEAT: return "Overheat";
    default: return "Unknown";
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(ADC_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
  int adcValue = analogRead(ADC_PIN);

  if (adcValue == 0) {
    Serial.println("Error: ADC value is zero. Check connections.");
    delay(1000);
    return;
  }

  // Calculate resistance of NTC thermistor
  float r_ntc = R_RESISTOR * (ADC_RESOLUTION / (float)adcValue - 1.0);

  // Calculate temperature in Celsius
  float T_kelvin = 1.0 / ((1.0 / T_NOMINAL) + (log(r_ntc / R_NOMINAL) / B_COEFFICIENT));
  float T_celsius = T_kelvin - 273.15;

  // Update state based on temperature
  updateState(T_celsius);

  // Control LED/Buzzer based on state
  if (heaterOn) {
    digitalWrite(LED_PIN, HIGH);
    if (currentState == OVERHEAT) {
      digitalWrite(BUZZER_PIN, HIGH); // Overheat alert
    } else {
      digitalWrite(BUZZER_PIN, LOW);
    }
  } else {
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, HIGH); // Warning buzzer if overheated
  }

  // Log to Serial
  Serial.print("ADC Value: ");
  Serial.print(adcValue);
  Serial.print(" | Temp: ");
  Serial.print(T_celsius);
  Serial.print(" °C | State: ");
  Serial.print(stateToString(currentState));
  Serial.print(" | Heater: ");
  Serial.println(heaterOn ? "ON" : "OFF");

  delay(1000); // 1 sec delay
}
