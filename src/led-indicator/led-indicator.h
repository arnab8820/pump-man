#include <Arduino.h>

class LedIndicator {
    private:
    int pin;
    bool state, inverted;
    int blinkDelay;
    bool blinkState;
    long blinkTime;

    public:
    LedIndicator(int _pin);
    LedIndicator(int _pin, bool _inverted);
    void changeState(bool _state);
    void toggleState();
    void setBlinkTime(int time);
    void setBlinkState(bool _state);
    void flash(int _time);
    void handleLed();
};