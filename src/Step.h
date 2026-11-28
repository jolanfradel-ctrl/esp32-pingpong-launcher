#ifndef STEP_H
#define STEP_H
#include <Arduino.h>

class Step {
  public:
    Step(int stepPin, int dirPin);
    void begin();
    void tourner(int pas, bool sens, int delai_us);
    void commander(int position, int vitesse);
  private:
    int _stepPin, _dirPin;
    int _currentPosition = 0;
};

#endif