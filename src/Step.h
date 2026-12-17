#ifndef STEP_H
#define STEP_H
#include <Arduino.h>

class Step {
  public:
    Step(int stepPin, int dirPin);
    void begin();
    bool initialiser(int pinFC, bool sensHome, long maxPas, int delai_us = 2000);
    void tourner(long pas, bool sens, int delai_us);
    void commander(long position, int vitesse);   // position absolue (pas), vitesse en pas/s
    long position() const { return _currentPosition; }
  private:
    int _stepPin, _dirPin;
    long _currentPosition = 0;
};

#endif