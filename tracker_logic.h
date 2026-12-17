#ifndef TRACKER_LOGIC_H
#define TRACKER_LOGIC_H

// Returns the bounded next servo angle for one axis.
// positiveLight is the sensor pair on the named positive side (left or top).
inline int trackerNextAngle(
    int currentAngle,
    int positiveLight,
    int negativeLight,
    int deadband,
    int angleStep,
    int minimumAngle,
    int maximumAngle,
    bool reverseDirection) {
  if (deadband < 0 || angleStep < 1 || minimumAngle > maximumAngle) {
    return currentAngle;
  }

  // Promote before subtracting so extreme int inputs cannot overflow on AVR.
  const long difference = static_cast<long>(positiveLight) - static_cast<long>(negativeLight);
  if (currentAngle < minimumAngle) return minimumAngle;
  if (currentAngle > maximumAngle) return maximumAngle;
  if (difference <= deadband && difference >= -deadband) {
    return currentAngle;
  }

  int direction = difference > 0 ? 1 : -1;
  if (reverseDirection) {
    direction = -direction;
  }

  long candidate = static_cast<long>(currentAngle) +
                   static_cast<long>(direction) * angleStep;
  if (candidate < minimumAngle) candidate = minimumAngle;
  if (candidate > maximumAngle) candidate = maximumAngle;
  return static_cast<int>(candidate);
}

#endif
