#pragma once

#include <Arduino.h>

// Limite pentru parametri: pune-le egale cu min/max ale slider-elor din HTML
constexpr float SETPOINT_MIN = 0.0f;
constexpr float SETPOINT_MAX = 30.0f;
constexpr float KP_MAX = 10.0f;
constexpr float KI_MAX = 1.0f;
constexpr float KD_MAX = 5.0f;

// Timpi pentru butonul SW
constexpr uint32_t DEBOUNCE_MS = 50;
constexpr uint32_t LONG_PRESS_MS = 1000;

enum class Mode
{
    MANUAL,
    REGULATOR
};

// Parametrii setati din server
struct Parameters
{
    float setpoint = 0.0f; // referinta (distanta dorita)
    float kp = 0.0f;
    float ki = 0.0f;
    float kd = 0.0f;

};

class SystemIO
{
public:
    SystemIO(uint8_t pinJoyStick_x, uint8_t pinSW);

    void begin();                               // in setup()
    bool updateMode();                          // true doar cand s-a schimbat modul (apasare lunga SW)
    void readJoystick();                        // citeste joystick-ul X in joyX
    bool setParameters(const Parameters &p);    // valideaza si memoreaza; false daca valorile sunt invalide
    void updateError(float newPosition);        // eroare = setpoint - pozitie

    Parameters params;
    float position = 0.0f; // pozitia masurata (va veni de la senzor)
    float error = 0.0f;    // setpoint - pozitie
    int joyX = 0;          // 0..4095
    Mode mode = Mode::MANUAL;

    void printParameters();

private:
    uint8_t pinJoyStick_x;
    uint8_t pinSW;
};