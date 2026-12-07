#pragma once
/*
***********************************************************************************************************************
    Single Command console input handler

    @@@TODO: remove once all single commands have been ported to standard commands

    Copyright (c) 2026 Erik Boskieft. All rights reserved.
    Released under the MIT License, see the LICENSE file for details.
***********************************************************************************************************************
*/
void listSingleCharCommands(void);
void doSingleCharCommand(char cmd);
void loopSingleCharCommands(unsigned long currentMillis);
