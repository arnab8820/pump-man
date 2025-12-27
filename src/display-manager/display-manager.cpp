#include "display-manager.h"

DisplayManager::DisplayManager() {
    lcd = new LiquidCrystal_I2C(0x27, 20, 2);
    lcd->init();
    lcd->cursor_off();
    lcd->backlight();
}

void DisplayManager::clear(){
    lcd->clear();
}

void DisplayManager::print(int x, int y, String data){
    lcd->setCursor(x, y);
    lcd->printstr(data.c_str());    
}

void DisplayManager::print(int x, int y, String data, int length){
    lcd->setCursor(x, y);
    lcd->printstr(data.c_str());
    for(int i = data.length(); i <= length; i++){
        lcd->print("");
    }
}

void DisplayManager::print(int row, String data, int allign){
    String str = data;
    switch (allign){
        case AL_LEFT:{
            for(int i = str.length(); i<=16; i++){
                str += " ";
            }
            break;
        }
        case AL_CENTER:{
            int pad = (16 - str.length())/2;
            for(int i=0; i<pad; i++){
                str = " " + str;
                str = str + " ";
            }
            break;
        }
        case AL_RIGHT:{
            for (size_t i = 0; i < str.length(); i++){
                str = " " + str;
            }
            break;           
        }
    }
    lcd->setCursor(0, row);
    lcd->printstr(str.c_str());
}

void DisplayManager::setAutoScroll(bool _autoScroll){
    autoScroll = _autoScroll;
    if(_autoScroll){
        lcd->autoscroll();
    } else {
        lcd->noAutoscroll();
    }
}

void DisplayManager::setBacklight(bool state){
    if(state){
        lcd->backlight();
    } else {
        lcd->noBacklight();
    }
}

void DisplayManager::loop(){
    if(millis() - scrollTimer < 200 || !autoScroll) return;
    lcd->scrollDisplayLeft();
    scrollTimer = millis();
}