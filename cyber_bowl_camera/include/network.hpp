#pragma once
#include <Arduino.h>


namespace Network 
{
    void begin();
    void update();
    void reconnectSoon();
    String apName();
    String apAddress();
    String stationName();
    String stationAddress();
    bool connected();
    int signalDbm();
}
