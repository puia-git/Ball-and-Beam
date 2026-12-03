#include "SystemIO.h"
#include <math.h>

SystemIO::SystemIO(uint8_t pinJoyStick_x, uint8_t pinSW)
    : pinJoyStick_x(pinJoyStick_x),
      pinSW(pinSW)
{
}

void SystemIO::begin()
{
    analogReadResolution(12); // 0..4095

    pinMode(pinJoyStick_x, INPUT);
    pinMode(pinSW, INPUT_PULLUP); // neapasat = HIGH, apasat = LOW
}

// Apasare lunga pe SW (>= LONG_PRESS_MS) schimba modul.
// Intoarce true doar in momentul schimbarii.
bool SystemIO::updateMode()
{
    static bool lastReading = HIGH;  // ultima citire bruta
    static bool stableState = HIGH;  // starea stabila dupa debounce
    static uint32_t lastChange = 0;  // cand s-a schimbat ultima citire bruta
    static uint32_t pressStart = 0;  // cand a inceput apasarea
    static bool longHandled = false; // apasarea curenta a schimbat deja modul

    uint32_t now = millis();
    bool reading = digitalRead(pinSW);

    if (reading != lastReading)
    {
        lastChange = now;
        lastReading = reading;
    }

    // citire stabila, diferita de starea anterioara
    if (now - lastChange > DEBOUNCE_MS && reading != stableState)
    {
        stableState = reading;
        if (stableState == LOW) // a inceput apasarea
        {
            pressStart = now;
            longHandled = false;
        }
        // la eliberare nu facem nimic: apasarea scurta nu are efect
    }

    // butonul e tinut apasat suficient de mult -> schimbam modul o singura data
    if (stableState == LOW && !longHandled && now - pressStart >= LONG_PRESS_MS)
    {
        longHandled = true;
        mode = (mode == Mode::MANUAL) ? Mode::REGULATOR : Mode::MANUAL;
        return true;
    }

    return false;
}

void SystemIO::readJoystick()
{
    joyX = analogRead(pinJoyStick_x);
}

bool SystemIO::setParameters(const Parameters &p)
{
    // refuzam NaN / infinit
    if (!isfinite(p.setpoint) || !isfinite(p.kp) || !isfinite(p.ki) || !isfinite(p.kd))
    {
        return false;
    }

    // limitam la intervalele din HTML
    params.setpoint = constrain(p.setpoint, SETPOINT_MIN, SETPOINT_MAX);
    params.kp = constrain(p.kp, 0.0f, KP_MAX);
    params.ki = constrain(p.ki, 0.0f, KI_MAX);
    params.kd = constrain(p.kd, 0.0f, KD_MAX);

    updateError(position); // setpoint nou -> eroare noua
    return true;
}

void SystemIO::updateError(float newPosition)
{
    position = newPosition;
    error = params.setpoint - position;
}

void SystemIO::printParameters()
{
    Serial.print("Kp=");
    Serial.print(params.kp);

    Serial.print(" -- Ki=");
    Serial.print(params.ki);

    Serial.print(" -- Kd=");
    Serial.print(params.kd);

    Serial.print(" -- Setpoint=");
    Serial.println(params.setpoint);
}

