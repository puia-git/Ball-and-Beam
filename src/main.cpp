#include <Arduino.h>
#include "SystemIO.h"
#include "ServerManager.h"

// ===== MODIFICA pinii si datele WiFi =====
constexpr uint8_t PIN_JOY_X = 33;
constexpr uint8_t PIN_SW = 25;

const char *WIFI_SSID = "nume retea";
const char *WIFI_PASS = "marfarea";

SystemIO sysIO(PIN_JOY_X, PIN_SW);
ServerManager server;

// Pozitia masurata: deocamdata 0, va veni de la senzorul de distanta.
// Pana atunci eroarea afisata = setpoint - 0.
float measuredPosition = 0.0f;

void setup()
{
    Serial.begin(9600);

    sysIO.begin();
    server.begin(WIFI_SSID, WIFI_PASS, sysIO);
}

void loop()
{
    static float lastSentError = 0.0f;
    static uint32_t lastStatusMs = 0;

    server.handleClient();

    sysIO.readJoystick(); // deocamdata nefolosit

    // apasare lunga pe SW -> schimbare mod
    if (sysIO.updateMode())
    {
        Serial.println(sysIO.mode == Mode::MANUAL ? "Mod MANUAL" : "Mod REGULATOR");
        server.sendStatus();
    }

    // actualizam eroarea si o trimitem la server doar daca s-a schimbat (max. o data la 100 ms)
    sysIO.updateError(measuredPosition);
    if (millis() - lastStatusMs >= 100 && fabsf(sysIO.error - lastSentError) > 0.01f)
    {
        lastStatusMs = millis();
        lastSentError = sysIO.error;
        server.sendStatus();
    }
}