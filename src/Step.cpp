#include "Step.h"

Step::Step(int stepPin, int dirPin) : _stepPin(stepPin), _dirPin(dirPin) {}

void Step::begin() {
  pinMode(_stepPin, OUTPUT);
  pinMode(_dirPin, OUTPUT);
}

void Step::tourner(int pas, bool sens, int delai_us) {
  digitalWrite(_dirPin, sens);
  for (int i = 0; i < pas; i++) {
    digitalWrite(_stepPin, HIGH); delayMicroseconds(5);
    digitalWrite(_stepPin, LOW);  delayMicroseconds(delai_us);
  }
}

void Step::commander(int position, int vitesse) {
  int delai_us = 1000000 / vitesse;
  tourner(position, HIGH, delai_us);
  delay(1000);
  tourner(position, LOW, delai_us);
}