#include "Step.h"

Step::Step(int stepPin, int dirPin) : _stepPin(stepPin), _dirPin(dirPin) {}

void Step::begin() {
  pinMode(_stepPin, OUTPUT);
  pinMode(_dirPin, OUTPUT);
  digitalWrite(_stepPin, LOW);
}


bool Step::initialiser(int pinFC, bool sensHome, long maxPas, int delai_us) {
  pinMode(pinFC, INPUT_PULLUP);
  digitalWrite(_dirPin, sensHome);
  long n = 0;
  while (digitalRead(pinFC) == HIGH && n < maxPas) {
    digitalWrite(_stepPin, HIGH); delayMicroseconds(5);
    digitalWrite(_stepPin, LOW);  delayMicroseconds(delai_us);
    n++;
  }
  bool ok = (digitalRead(pinFC) == LOW);
  if (ok) _currentPosition = 0;
  return ok;
}

void Step::tourner(long pas, bool sens, int delai_us) {
  digitalWrite(_dirPin, sens);
  for (long i = 0; i < pas; i++) {
    digitalWrite(_stepPin, HIGH); delayMicroseconds(5);
    digitalWrite(_stepPin, LOW);  delayMicroseconds(delai_us);
  }
  _currentPosition += sens ? pas : -pas;
}

void Step::commander(long position, int vitesse) {
  if (vitesse <= 0) return;
  long delta = position - _currentPosition;
  if (delta == 0) return;
  tourner(labs(delta), delta > 0, 1000000 / vitesse);
}