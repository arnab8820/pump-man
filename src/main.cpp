#include <Arduino.h>
#include <ESPWifiAssist.h>
#include <ArduinoOTA.h>
#include <SmartTime.h>
#include <ESP8266mDNS.h>
#include "display-manager/display-manager.h"
#include "led-indicator/led-indicator.h"

#define RENCA D7 //CLk
#define RENCB D6 //DT
#define BTN D5 // button pin

#define PUMP_PIN D0 // Pump Control Pin

#define RES_TANK_LED_PIN D4
#define RES_TANK_SENSOR_PIN A0
#define PUMP_LED_PIN D3
#define BUZZER_PIN D8

#define IDLE_TIMEOUT 15000
#define IDLE_BACKLIGHT_TIMEOUT 60000

#define SHORT_BUZZ 100
#define LONG_BUZZ 500

DisplayManager* displayManager = new DisplayManager();
ESPWifiAssist wifi = ESPWifiAssist("Pump Man", "");
SmartTime timeProvider(19800, 0, "pool.ntp.org", "time.nist.gov");

LedIndicator resTankLed(RES_TANK_LED_PIN, true);
LedIndicator pumpIndicator(PUMP_LED_PIN, true);
LedIndicator buzzer(BUZZER_PIN, false);

int opMode = 0;
long displayUpdateTime;
long lastRotationTime;
long debounceDelay = 200;
bool pumpState = false;
long timerVal = 0;
int timerStep = 1;
long lastInteractionTime = millis();
bool backlight = true;
bool resTankState = true;
long resTankCheckTime = 0;
long opStartTime = 0;
bool displayClear = false;

void setPump(bool state){
  pumpState = state;
  digitalWrite(PUMP_PIN, state?HIGH:LOW);
  pumpIndicator.setBlinkState(state);
  pumpIndicator.changeState(false);
  lastInteractionTime = millis();
}

IRAM_ATTR void handleRotaryEnc(){
  if(millis() - lastRotationTime < debounceDelay || pumpState) return;
  lastRotationTime = millis();
  lastInteractionTime = millis(); 
  if(opMode == 0){
    displayClear = true;
  }
  opMode = 2;
  backlight = true;
  if(digitalRead(RENCA) != digitalRead(RENCB)){
    // CW rotation
    if(timerVal < 20 * 60){
      timerVal += 30;
    }
  } else {
    // CCW rotation
    if(timerVal > 30){
      timerVal -= 30;
    }
  }
}

IRAM_ATTR void handleButton(){
  if(millis() - lastRotationTime < debounceDelay) return; 
  lastRotationTime = millis();
  lastInteractionTime = millis();
  backlight = true;

  if(pumpState){
    setPump(false);
    buzzer.flash(SHORT_BUZZ);
    return;
  }

  displayClear = true;
  if(opMode == 2 && timerVal > 0){
    timerStep = -1;
  } else {
    opMode = 1;
    timerStep = 1;
    timerVal = 0;
  }
  setPump(true);
  opStartTime = millis();
  buzzer.flash(SHORT_BUZZ);
}

void setupOta(){
  MDNS.begin("Pump-Man");
  ArduinoOTA.setHostname("Pump-Man");

  ArduinoOTA.onStart([]() {
    displayManager->clear();
    displayManager->setBacklight(true);
    displayManager->print(0, "OTA UPDATE", AL_CENTER);
  });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progress: %u%%\r", (progress * 100) / total);
    String prog = "Progress: " + String((progress * 100) / total) + "%";
    displayManager->print(1, prog, AL_CENTER);
  });

  ArduinoOTA.onEnd([]() {
    Serial.println("\nUpdate complete.");
    displayManager->clear();
    displayManager->print(0, "UPDATE COMPLETE", AL_CENTER);
  });

  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
    else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
    else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
    else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
    else if (error == OTA_END_ERROR) Serial.println("End Failed");
  });
  
  ArduinoOTA.begin();
}

void checkResTank(){
  if(millis() - resTankCheckTime < 1000) return; // Check every second
  resTankCheckTime = millis();
  bool newState = analogRead(RES_TANK_SENSOR_PIN) > 1000;
  if(newState == resTankState) return;
  resTankState = newState;
  resTankLed.changeState(newState);
  if(pumpState && !resTankState){
    setPump(false);
    buzzer.flash(LONG_BUZZ);
    displayManager->clear();
    displayManager->print(1, "RES TANK LOW", AL_CENTER);
    // delay(200);
    buzzer.flash(LONG_BUZZ); 
  }
}

String formatTime(int totalSeconds){
    int minutes = (totalSeconds % 3600) / 60;
    int seconds = totalSeconds % 60;
    char buffer[9];
    sprintf(buffer, "%02d:%02d", minutes, seconds);
    return String(buffer);
}

void setup() {
  Serial.begin(115200);
  
  wifi.setHostName("Pump-Man");
  wifi.onWifiConnected([](String ssid){
    timeProvider.sync();
    setupOta();
  });
  wifi.beginWifi();
  pinMode(BTN, INPUT_PULLUP);
  pinMode(RENCA, INPUT_PULLUP);
  pinMode(RENCB, INPUT_PULLUP);
  pinMode(RES_TANK_SENSOR_PIN, INPUT);
  pinMode(PUMP_PIN, OUTPUT);
  
  pumpIndicator.setBlinkTime(300);
  attachInterrupt(digitalPinToInterrupt(BTN), handleButton, FALLING);
  attachInterrupt(digitalPinToInterrupt(RENCA), handleRotaryEnc, FALLING);
  bool newState = analogRead(RES_TANK_SENSOR_PIN) > 1000;
  resTankState = newState;
  resTankLed.changeState(newState);
}

void loop() {
  if(displayClear){
    displayManager->clear();
    displayClear = false;
  }
  switch (opMode){
    case 0:{
      displayManager->print(0, timeProvider.getFormattedTime("HH:mm {a}"), AL_CENTER);
      displayManager->print(1, timeProvider.getFormattedTime("dd-MM-yyyy"), AL_CENTER);
      break;
    }
    case 1:{
      if(!pumpState) break;
      String msg = "FREE FLOW  ";
      int elapsedTime = (millis() - opStartTime)/1000;
      msg += formatTime(elapsedTime);
      displayManager->print(0, 0, msg);
      lastInteractionTime = millis();
      break;
    }
    case 2:{
      String msg = "TIMER      "; 
      if(!pumpState){
        msg += formatTime(timerVal);
        displayManager->print(0, 0, msg);
        break;
      }
      int remainingTime = ((opStartTime + (timerVal*1000)) - millis())/1000;
      if(remainingTime <= 0){
        setPump(false);
        buzzer.flash(LONG_BUZZ);
        timerVal = 0;
        msg += formatTime(timerVal);
        displayManager->print(0, 0, msg);
        break;
      }
      msg += formatTime(remainingTime);
      displayManager->print(0, 0, msg);
      lastInteractionTime = millis();
      break;
    }
  }
  
  if(opMode > 0 && millis() - lastInteractionTime > IDLE_TIMEOUT){
    opMode = 0;
    timerVal = 0;
  }
  if(backlight && millis() - lastInteractionTime > IDLE_BACKLIGHT_TIMEOUT){
    backlight = false;
    displayManager->setBacklight(false);
  }
  if(backlight){
    displayManager->setBacklight(true);
  }
  displayManager->loop();
  wifi.monitorWifiConnection();
  ArduinoOTA.handle();
  pumpIndicator.handleLed();
  resTankLed.handleLed();
  buzzer.handleLed();
  checkResTank();
}