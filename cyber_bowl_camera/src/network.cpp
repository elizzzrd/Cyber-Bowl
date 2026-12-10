#include "network.hpp"
#include "config.hpp"
#include <WiFi.h>
#include <ESPmDNS.h>

#if __has_include("wifi_backup.local.hpp")
#include "wifi_backup.local.hpp"
#else
constexpr char BACKUP_WIFI_SSID[] = "";
constexpr char BACKUP_WIFI_PASSWORD[] = "";
#endif

namespace 
{
    char apSsid[40] = {};
    portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
    bool pending = false;

    uint32_t requestedMs = 0;
    uint32_t lastAttemptMs = 0;

    constexpr uint32_t CONNECT_TIMEOUT_MS = 30000;
    bool tryingBackup = false;
    bool mdnsStarted = false;
    bool wasConnected = false;

    void connect(const CameraConfig::Data& data, bool preferBackup)
    {
        const bool hasPrimary = data.ssid[0];
        const bool hasBackup = BACKUP_WIFI_SSID[0];
        tryingBackup = hasBackup && (preferBackup || !hasPrimary);

        WiFi.disconnect(false, false);
        if (tryingBackup)
            WiFi.begin(BACKUP_WIFI_SSID, BACKUP_WIFI_PASSWORD);
        else if (hasPrimary)
            WiFi.begin(data.ssid, data.password);

        lastAttemptMs = millis();
    }
}


void Network::begin()
{
    WiFi.persistent(false);
    WiFi.mode(WIFI_AP_STA);
    WiFi.setAutoReconnect(false);
    WiFi.setSleep(false);
    WiFi.setHostname("cyberbowl-camera");

    const String mac = WiFi.macAddress();
    String suffix = mac.substring(mac.length() - 5);

    suffix.replace(":", "");
    snprintf(apSsid, sizeof(apSsid), "CyberBowl-Camera-%s", suffix.c_str());
    const auto data = CameraConfig::get();

    WiFi.softAP(apSsid, data.apPassword, 1, false, 2);
    connect(data, false);

    Serial.printf("Camera setup Wi-Fi: %s\nCamera setup URL: http://%s/\n", apSsid, apAddress().c_str());
}


void Network::reconnectSoon()
{
    portENTER_CRITICAL(&mux); 
    pending = true; 
    requestedMs = millis(); 
    portEXIT_CRITICAL(&mux);
}


void Network::update()
{
    bool reconnect = false;

    portENTER_CRITICAL(&mux);
    if (pending && millis() - requestedMs >= 1500) 
    { 
        pending = false; 
        reconnect = true; 
    }
    portEXIT_CRITICAL(&mux);

    if (reconnect) 
    {
        if (mdnsStarted) 
        { 
            MDNS.end(); 
            mdnsStarted = false; 
        }

        const auto data = CameraConfig::get();
        WiFi.softAP(apSsid, data.apPassword, 1, false, 2);
        wasConnected = false;
        connect(data, false);
        return;
    }

    if (connected()) 
    {
        if (!mdnsStarted) 
        {
            mdnsStarted = MDNS.begin("cyberbowl-camera");
            if (mdnsStarted) MDNS.addService("http", "tcp", 80);
        }

        if (!wasConnected)
        {
            Serial.printf("Camera Wi-Fi: %s\nCamera LAN URL: http://%s/ or http://cyberbowl-camera.local/\n",
                          stationName().c_str(), stationAddress().c_str());
        }
        wasConnected = true;
    }
    else if (wasConnected || millis() - lastAttemptMs >= CONNECT_TIMEOUT_MS)
    {
        if (mdnsStarted)
        {
            MDNS.end();
            mdnsStarted = false;
        }

        const auto data = CameraConfig::get();
        // After losing a connection, start with the primary profile again.
        const bool preferBackup = !wasConnected && !tryingBackup;
        wasConnected = false;
        if (data.ssid[0] || BACKUP_WIFI_SSID[0])
            connect(data, preferBackup);
        else
            lastAttemptMs = millis();
    }
}


String Network::apName()           { return apSsid; }
String Network::apAddress()        { return WiFi.softAPIP().toString(); }
String Network::stationName()      { return connected() ? WiFi.SSID() : String(""); }
String Network::stationAddress()   { return connected() ? WiFi.localIP().toString() : String(""); }
bool Network::connected()          { return WiFi.status() == WL_CONNECTED; }
int Network::signalDbm()           { return connected() ? WiFi.RSSI() : 0; }
