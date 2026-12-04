#ifndef HARDWARE_H
#define HARDWARE_H

// =============================
// ⚙️ UTILITY FUNCTIONS (SPI select & buzzer)
// =============================
void initHardwarePins();
void selectRFID();
void selectSD();
void deselectAll();
void beep();

#endif  // HARDWARE_H
