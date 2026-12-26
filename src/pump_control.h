#pragma once
#include <Arduino.h>
void pumpInit();
void pumpTick();                       // call every ~100 ms, never blocks
bool pumpRequestStart(String& why);    // MANUAL start command
void pumpRequestStop(const char* why);
bool pumpResetFault(String& why);
void pumpSetMode(int mode);
bool inNightWindow();
int minutesNow();                      // -1 if time not synced
