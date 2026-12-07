#pragma once
/*
***********************************************************************************************************************
    OLED Display

    Driver for 128x64 OLED display via I2C

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
#include <U8g2lib.h>

void startOledLog(void);
extern U8X8LOG oledLog;
