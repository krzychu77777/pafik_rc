#ifndef PAFIK_VEHICLE
#define PAFIK_VEHICLE

#include "CommCenter.h"

enum SteeringMode {AUTO,MANUAL};

class Vehicle {
public:
    SteeringMode mode;
    uint8_t radio_pipe = 0;

    Vehicle() {
        mode = MANUAL;
    }
            
    void parse_incoming_steering (ControlInbox& inbox) {
        if(inbox.radio_fresh && inbox.radio_msg.flags) {
            
            continue;
        }
    }
};

#endif