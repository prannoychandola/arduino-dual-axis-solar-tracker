#include <cassert>
#include "../tracker_logic.h"

int main() {
  assert(trackerHasEnoughLight(0, 0, 0, 0, 0));
  assert(!trackerHasEnoughLight(10, 20, 10, 20, 16));
  assert(trackerHasEnoughLight(10, 20, 10, 20, 15));
  // Property check over a grid of real ADC values and allowed angles.
  for (int angle = 10; angle <= 170; angle += 4) {
    for (int left = 0; left <= 1023; left += 31) {
      for (int right = 0; right <= 1023; right += 47) {
        for (int reverse = 0; reverse <= 1; ++reverse) {
          int next = trackerNextAngle(angle, left, right, 35, 1, 10, 170, reverse);
          assert(next >= 10 && next <= 170);
          assert(next >= angle - 1 && next <= angle + 1);
          if (left - right <= 35 && right - left <= 35) assert(next == angle);
        }
      }
    }
  }
  // Differences at or inside the deadband are ignored.
  assert(trackerNextAngle(90, 500, 465, 35, 1, 10, 170, false) == 90);
  assert(trackerNextAngle(90, 500, 464, 35, 1, 10, 170, false) == 91);

  // A brighter left/top side nudges the corresponding axis positive.
  assert(trackerNextAngle(90, 700, 200, 35, 1, 10, 170, false) == 91);
  assert(trackerNextAngle(90, 200, 700, 35, 1, 10, 170, false) == 89);

  // Reversal is independently configurable for either axis.
  assert(trackerNextAngle(90, 700, 200, 35, 1, 10, 170, true) == 89);

  // Bounds are enforced and no servo movement is requested beyond them.
  assert(trackerNextAngle(170, 700, 200, 35, 1, 10, 170, false) == 170);
  assert(trackerNextAngle(10, 200, 700, 35, 1, 10, 170, false) == 10);
  assert(trackerNextAngle(90, 700, 200, 5, 4, 10, 170, false) == 94);
  assert(trackerNextAngle(90, 700, 200, 5, 4, 100, 80, false) == 90);
  // Recover invalid angle state even with balanced light.
  assert(trackerNextAngle(181, 400, 400, 35, 1, 10, 170, false) == 170);
  assert(trackerNextAngle(0, 400, 400, 35, 1, 10, 170, true) == 10);
  assert(trackerNextAngle(169, 700, 200, 5, 4, 10, 170, false) == 170);
  assert(trackerNextAngle(11, 200, 700, 5, 4, 10, 170, false) == 10);
}
