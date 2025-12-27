#include "led-indicator.h"

LedIndicator::LedIndicator(int _pin){
    pin = _pin;
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
}

LedIndicator::LedIndicator(int _pin, bool _inverted){
    pin = _pin;
    inverted = _inverted;
    pinMode(pin, OUTPUT);
    digitalWrite(pin, _inverted?HIGH:LOW);
}

void LedIndicator::changeState(bool _state){
    state = _state;
    digitalWrite(pin, inverted?!state:state);
}

void LedIndicator::toggleState(){
    state = !state;
    digitalWrite(pin, state);
}

void LedIndicator::setBlinkTime(int time){
    blinkDelay = time;
}

void LedIndicator::setBlinkState(bool _state){
    blinkState = _state;
}

void LedIndicator::flash(int _time)
{
    this->changeState(true);
    delay(_time);
    this->changeState(false);
}

void LedIndicator::handleLed(){
    if(blinkState && millis() - blinkTime >= blinkDelay){
        blinkTime = millis();
        this->toggleState();
    }
}
