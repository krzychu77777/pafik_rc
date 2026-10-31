#ifndef PAFIK_LCD_LOG_SINK
#define PAFIK_LCD_LOG_SINK

#include <Arduino.h>
#include <stdint.h>

#include "ArduinoIO.h"
#include "../../../../shared/CommProtocol.h"

class LcdLogSink
{
private:
    ShiftRegister& shiftRegister;

public:
    LcdLogSink(ShiftRegister& shiftRegister): shiftRegister(shiftRegister) {}

    void systemLog(LogType type, LogCode code){
        shiftRegister.lcdClear();
        shiftRegister.lcdSetCursor(0,0);
        shiftRegister.lcdPrint("[System:]");
        shiftRegister.lcdPrint(logTypeToString(type));

        shiftRegister.lcdSetCursor(0,1);
        shiftRegister.lcdPrint(logCodeToString(code));
    }

    void backlog(LogType type, LogCode code) {
        shiftRegister.lcdClear();
        shiftRegister.lcdSetCursor(0,0);
        shiftRegister.lcdPrint("[Pafik:] ");
        shiftRegister.lcdPrint(logTypeToString(type));

        shiftRegister.lcdSetCursor(0,1);
        shiftRegister.lcdPrint(logCodeToString(code));
    }

};


#endif