#pragma once

void switchesBegin();
void switchesPoll();

// Debounced contact state: true = closed (to GND), false = open
bool switchFanClosed();
bool switchLightClosed();
