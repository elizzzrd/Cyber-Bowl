#include "clock.hpp"
#include "pins.hpp"
#include "settings.hpp"
#include <Arduino.h>
#include <Wire.h>

namespace
{
    constexpr uint8_t DS3231_ADDRESS = 0x68;
    constexpr uint8_t STATUS_REGISTER = 0x0f;
    constexpr uint8_t OSCILLATOR_STOPPED = 0x80;
    constexpr uint32_t I2C_TIMEOUT_MS = 50;

    RTC_DS3231 rtc;
    DateTime cached(2026, 1, 1, 0, 0, 0);
    bool available = false;
    bool timeValid = false;
    uint32_t lastMs = 0;

    bool validDate(const DateTime& date)
    {
        return date.isValid() && date.year() >= 2024 && date.year() <= 2099;
    }

    bool readRegisters(uint8_t reg, uint8_t* bytes, uint8_t count)
    {
        Wire.beginTransmission(DS3231_ADDRESS);
        Wire.write(reg);
        const uint8_t error = Wire.endTransmission(false);
        if (error != 0) {
            Serial.printf("RTC: I2C error %u at register 0x%02x\n", error, reg);
            return false;
        }
        const size_t received = Wire.requestFrom(DS3231_ADDRESS, count);
        if (received != count) {
            while (Wire.available()) Wire.read();
            Serial.printf("RTC: incomplete read %u/%u\n",
                          static_cast<unsigned>(received), count);
            return false;
        }
        for (uint8_t i = 0; i < count; ++i) bytes[i] = Wire.read();
        return true;
    }

    bool decodeBcd(uint8_t raw, uint8_t& value)
    {
        if ((raw & 0x0f) > 9 || (raw >> 4) > 9) return false;
        value = (raw >> 4) * 10 + (raw & 0x0f);
        return true;
    }

    bool readClock(DateTime& date, bool& oscillatorStopped)
    {
        uint8_t bytes[7];
        uint8_t status;
        if (!readRegisters(0, bytes, sizeof(bytes)) ||
            !readRegisters(STATUS_REGISTER, &status, 1)) return false;

        uint8_t second, minute, hour, day, month, year;
        const bool twelveHour = (bytes[2] & 0x40) != 0;
        if (!decodeBcd(bytes[0], second) ||
            !decodeBcd(bytes[1], minute) ||
            !decodeBcd(bytes[2] & (twelveHour ? 0x1f : 0x3f), hour) ||
            !decodeBcd(bytes[4], day) ||
            !decodeBcd(bytes[5] & 0x1f, month) ||
            !decodeBcd(bytes[6], year)) return false;

        if (twelveHour) {
            if (hour < 1 || hour > 12) return false;
            hour = hour % 12 + ((bytes[2] & 0x20) ? 12 : 0);
        }
        // The application supports 2024–2099.
        if ((bytes[5] & 0x80) || second > 59 || minute > 59 || hour > 23 ||
            day < 1 || day > 31 || month < 1 || month > 12) return false;

        date = DateTime(2000 + year, month, day, hour, minute, second);
        if (!validDate(date)) return false;
        oscillatorStopped = (status & OSCILLATOR_STOPPED) != 0;
        return true;
    }

    bool refresh()
    {
        DateTime candidate;
        bool stopped = false;
        const bool wasAvailable = available;
        // An ACK confirms presence independently of the calendar contents.
        Wire.beginTransmission(DS3231_ADDRESS);
        available = Wire.endTransmission() == 0;
        timeValid = available && readClock(candidate, stopped) && !stopped;
        if (timeValid) cached = candidate;
        if (available != wasAvailable)
            Serial.println(available ? "RTC: connected" : "RTC: disconnected, retrying automatically");
        return available;
    }
}

void Clock::begin()
{
    Wire.begin(Pins::RTC_SDA_PIN, Pins::RTC_SCL_PIN);
    Wire.setClock(100000);
    Wire.setTimeOut(I2C_TIMEOUT_MS);
    retry();
}

bool Clock::retry()
{
    // Reinitialize the bus as well as the library for a manual recovery.
    Wire.end();
    Wire.begin(Pins::RTC_SDA_PIN, Pins::RTC_SCL_PIN);
    Wire.setClock(100000);
    Wire.setTimeOut(I2C_TIMEOUT_MS);
    rtc.begin(&Wire);
    lastMs = millis();
    return refresh();
}

void Clock::update()
{
    const uint32_t now = millis();
    if (now - lastMs < Settings::RTC_INTERVAL_MS) return;
    lastMs = now;
    // Keep polling after a transient error. Never use stale time for scheduling.
    refresh();
}

bool Clock::connected() { return available; }
bool Clock::valid() { return available && timeValid; }
DateTime Clock::now() { return cached; }

bool Clock::set(const DateTime& date)
{
    if (!validDate(date)) return false;
    if (!available && !retry()) return false;
    rtc.adjust(date);
    refresh();
    lastMs = millis();
    if (!timeValid) return false;
    const uint32_t actual = cached.unixtime();
    const uint32_t expected = date.unixtime();
    timeValid = actual >= expected && actual - expected <= 1;
    return timeValid;
}
