#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define AL_LEFT 0
#define AL_CENTER 1
#define AL_RIGHT 2

class DisplayManager
{
    private:
        long scrollTimer = 0;
        LiquidCrystal_I2C* lcd;
        bool autoScroll = false;
            

    public:
        enum Alignment { RIGHT, LEFT, CENTER };
        DisplayManager();
        void clear();
        void print(int x, int y, String data);
        void print(int x, int y, String data, int length);
        void print(int row, String data, int allign);
        void setAutoScroll(bool autoScroll);
        void setBacklight(bool state);
        void loop();
};
