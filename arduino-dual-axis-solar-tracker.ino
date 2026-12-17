#include <Servo.h>
#include "tracker_logic.h"

// Directional light readings. Change these pins to match your Arduino Uno setup.
const byte TOP_LEFT_PIN = A0;
const byte TOP_RIGHT_PIN = A1;
const byte BOTTOM_LEFT_PIN = A2;
const byte BOTTOM_RIGHT_PIN = A3;

// Servo signal pins.
const byte AZIMUTH_SERVO_PIN = 9;
const byte ELEVATION_SERVO_PIN = 10;

// Tune these values for the panel mount and lighting conditions.
const int START_ANGLE = 90;
const int MIN_ANGLE = 10;
const int MAX_ANGLE = 170;
const byte SAMPLES_PER_SENSOR = 4;    // Average short bursts to reduce ADC noise.
const int LIGHT_DEADBAND = 35;       // Ignore small differences to prevent jitter.
const int ANGLE_STEP = 1;             // Degrees moved per correction.
const unsigned long UPDATE_INTERVAL_MS = 50;
const unsigned long SERIAL_INTERVAL_MS = 250;
const int MIN_MEAN_LIGHT = 0; // Disabled until calibrated for the actual LDR circuit.

static_assert(SAMPLES_PER_SENSOR > 0, "Sensor sample count must be positive");
static_assert(MIN_ANGLE >= 0 && MAX_ANGLE <= 180 && MIN_ANGLE <= START_ANGLE &&
              START_ANGLE <= MAX_ANGLE, "Servo angle configuration is invalid");
static_assert(LIGHT_DEADBAND >= 0 && ANGLE_STEP > 0, "Tracking increments are invalid");
static_assert(MIN_MEAN_LIGHT >= 0 && MIN_MEAN_LIGHT <= 1023, "ADC threshold is invalid");
static_assert(UPDATE_INTERVAL_MS > 0 && SERIAL_INTERVAL_MS > 0, "Intervals must be positive");

// Flip either direction if that axis turns away from the brighter side.
const bool REVERSE_AZIMUTH = false;
const bool REVERSE_ELEVATION = false;

Servo azimuthServo;
Servo elevationServo;

int azimuthAngle = START_ANGLE;
int elevationAngle = START_ANGLE;
unsigned long lastUpdate = 0;
unsigned long lastLog = 0;

int readSensor(byte pin) {
  long sum = 0;
  for (byte sample = 0; sample < SAMPLES_PER_SENSOR; ++sample) {
    sum += analogRead(pin);
  }
  return static_cast<int>(sum / SAMPLES_PER_SENSOR);
}

void setup() {
  azimuthServo.attach(AZIMUTH_SERVO_PIN);
  elevationServo.attach(ELEVATION_SERVO_PIN);

  azimuthServo.write(azimuthAngle);
  elevationServo.write(elevationAngle);

  Serial.begin(9600);
}

void loop() {
  if (millis() - lastUpdate < UPDATE_INTERVAL_MS) {
    return;
  }
  lastUpdate = millis();

  // Capture every sensor once per update. Both axes use the same averaged snapshot.
  const int topLeft = readSensor(TOP_LEFT_PIN);
  const int topRight = readSensor(TOP_RIGHT_PIN);
  const int bottomLeft = readSensor(BOTTOM_LEFT_PIN);
  const int bottomRight = readSensor(BOTTOM_RIGHT_PIN);

  const int leftLight = (topLeft + bottomLeft) / 2;
  const int rightLight = (topRight + bottomRight) / 2;
  const int topLight = (topLeft + topRight) / 2;
  const int bottomLight = (bottomLeft + bottomRight) / 2;

  const bool enoughLight = trackerHasEnoughLight(topLeft, topRight, bottomLeft,
                                                 bottomRight, MIN_MEAN_LIGHT);
  bool changed = false;
  if (enoughLight) {

    const int nextAzimuth = trackerNextAngle(
        azimuthAngle, leftLight, rightLight, LIGHT_DEADBAND, ANGLE_STEP,
        MIN_ANGLE, MAX_ANGLE, REVERSE_AZIMUTH);
    if (nextAzimuth != azimuthAngle) {
      azimuthAngle = nextAzimuth;
      azimuthServo.write(azimuthAngle);
      changed = true;
    }

    const int nextElevation = trackerNextAngle(
        elevationAngle, topLight, bottomLight, LIGHT_DEADBAND, ANGLE_STEP,
        MIN_ANGLE, MAX_ANGLE, REVERSE_ELEVATION);
    if (nextElevation != elevationAngle) {
      elevationAngle = nextElevation;
      elevationServo.write(elevationAngle);
      changed = true;
    }

  }
  // Serial diagnostics are rate-limited independently of the control loop.
  if (lastUpdate - lastLog < SERIAL_INTERVAL_MS) return;
  lastLog = lastUpdate;
  // Serial output makes it easier to tune the deadband and rotation directions.
  Serial.print("L/R: ");
  Serial.print(leftLight);
  Serial.print("/");
  Serial.print(rightLight);
  Serial.print("  T/B: ");
  Serial.print(topLight);
  Serial.print("/");
  Serial.print(bottomLight);
  Serial.print("  Angles: ");
  Serial.print(azimuthAngle);
  Serial.print("/");
  Serial.print(elevationAngle);
  if (!enoughLight) {
    Serial.print("  low-light hold");
  } else if (changed) {
    Serial.print("  tracking");
  }
  Serial.println();
}
