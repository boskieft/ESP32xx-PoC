#pragma once
/*
***********************************************************************************************************************
    NeoPixel Ring

    Animate rotating pixel on NeoPixel ring

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
void allBlackNeopixelRing(void);
bool startNeopixelRing(void);
void loopNeopixelRing(unsigned long currentMillis);

// For testing via Console
void killNeopixelRing(void);
void logNeopixelStatistics(void);
void rotateLeftRing(void);
void rotateRightRing(void);
