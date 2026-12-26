#pragma once
void ioInit();
void ioPoll();                 // debounce DIs, read pot, update level simulation
void ioSetRelay(bool on);
void ioSetFaultLed(bool on);
void ioBeep(int ms);
