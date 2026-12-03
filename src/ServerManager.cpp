#include "ServerManager.h"

#include <LittleFS.h>    // fisierele html/css/js din flash
#include <WiFi.h>        // conectare WiFi
#include <ESPmDNS.h>     // domeniu ballandbeam.local
#include <ArduinoJson.h> // json

static const char *HOSTNAME = "ballandbeam";

ServerManager::ServerManager()
    : server(80), webSocket(81) {};

void ServerManager::connectWiFi(const char *ssid, const char *password)
{
    WiFi.begin(ssid, password);

    Serial.print("Se incearca conectarea Wifi cu SSID: " + String(ssid));

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
    }
    Serial.print("\nConectat la retea cu adresa IP: ");
    Serial.println(WiFi.localIP());
}

void ServerManager::serveFile(const char *path, const char *contentType)
{
    File f = LittleFS.open(path, "r");
    if (!f)
    {
        server.send(404, "text/plain", "Fisier lipsa");
        return;
    }
    server.streamFile(f, contentType);
    f.close();
}

static void littleFSChecker()
{
    if (!LittleFS.begin(true))
    {
        Serial.println("LittleFS a esuat");
        return;
    }
    File root = LittleFS.open("/");
    File file = root.openNextFile();
    Serial.println("--- Fisiere gasite pe LittleFS: ---");
    while (file)
    {
        Serial.print("FILE: ");
        Serial.println(file.name());
        file = root.openNextFile();
    }
    Serial.println("----------------------------------");
}

void ServerManager::begin(const char *ssid, const char *password, SystemIO &io)
{
    sysIO = &io;

    connectWiFi(ssid, password);

    if (!MDNS.begin(HOSTNAME))
    {
        Serial.println("Eroare la configurarea mDNS!");
    }
    else
    {
        Serial.println("mDNS pornit! Poti accesa: http://ballandbeam.local");
    }

    littleFSChecker();

    server.on("/", [this]()
              { serveFile("/index.html", "text/html"); });
    server.on("/style.css", [this]()
              { serveFile("/style.css", "text/css"); });
    server.on("/script.js", [this]()
              { serveFile("/script.js", "application/javascript"); });

    server.begin();
    webSocket.begin();

    webSocket.onEvent([this](uint8_t num, WStype_t type, uint8_t *payload, size_t length)
                      { webSocketEvent(num, type, payload, length); });
}

void ServerManager::webSocketEvent(uint8_t num, WStype_t type,
                                   uint8_t *payload, size_t length)
{
    switch (type)
    {
    case WStype_DISCONNECTED:
        Serial.println("Client Disconnected");
        break;

    case WStype_CONNECTED:
        Serial.println("Client Connected");
        sendParams(); // browserul afla imediat parametrii, eroarea si modul
        sendStatus();
        break;

    case WStype_TEXT:
    {
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, payload, length);
        if (error)
        {
            Serial.println("JSON parsing failed!");
            return;
        }

        // "| valoare" = valoare implicita daca lipseste campul
        Parameters p;
        p.setpoint = doc["setpoint"] | sysIO->params.setpoint;
        p.kp = doc["kp"] | sysIO->params.kp;
        p.ki = doc["ki"] | sysIO->params.ki;
        p.kd = doc["kd"] | sysIO->params.kd;

        if (sysIO->setParameters(p))
        {
            Serial.println("Parametri actualizati!");
            sysIO->printParameters();
        }
        else
        {
            Serial.println("Parametri invalizi, ignorati");
        }

        // trimitem mereu ce foloseste placa, ca pagina sa arate valorile reale
        sendParams();
        sendStatus();
        break;
    }

    default:
        break;
    }
}

void ServerManager::sendParams()
{
    JsonDocument doc;
    doc["type"] = "params";
    doc["setpoint"] = sysIO->params.setpoint;
    doc["kp"] = sysIO->params.kp;
    doc["ki"] = sysIO->params.ki;
    doc["kd"] = sysIO->params.kd;

    String out;
    serializeJson(doc, out);
    webSocket.broadcastTXT(out);
}

void ServerManager::sendStatus()
{
    JsonDocument doc;
    doc["type"] = "status";
    doc["error"] = sysIO->error;
    doc["mode"] = (sysIO->mode == Mode::MANUAL) ? "MANUAL" : "REGULATOR";

    String out;
    serializeJson(doc, out);
    webSocket.broadcastTXT(out);
}

void ServerManager::handleClient()
{
    server.handleClient();
    webSocket.loop();
}