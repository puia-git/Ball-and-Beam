#pragma once

#include <Arduino.h>
#include <WebServer.h>        // server HTTP (port 80)
#include <WebSocketsServer.h> // server WebSocket (port 81)
#include "SystemIO.h"

class ServerManager
{
public:
    ServerManager();

    void begin(const char *ssid, const char *password, SystemIO &io);
    void handleClient();

    void sendParams(); // setpoint, kp, ki, kd acceptate -> browser (actualizeaza slidere)
    void sendStatus(); // eroare si mod -> browser (doar afisare)

private:
    void connectWiFi(const char *ssid, const char *password);
    void serveFile(const char *path, const char *contentType);
    void webSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length);

    WebServer server;
    WebSocketsServer webSocket;
    SystemIO *sysIO = nullptr;
};