
#ifndef INA219_CURR_H
#define INA219_CURR_H

#include <Arduino.h>
#include <Wire.h>
#include <math.h>

#define INA219_ADDR      0x40
#define INA219_REG_CFG   0x00
#define INA219_REG_SHUNT 0x01
#define INA219_SHUNT_OHM 0.05f   // Ваш шунт 2W 50mR (R050)
#define INA219_INVERT    1       // Поставьте -1, если заряд и разряд перепутаны

// ESP32-C3 SuperMini
#define INA219_SDA       4       // GPIO4 — SDA
#define INA219_SCL       5       // GPIO5 — SCL

static float s_inaRawA     = 0.0f;
static float s_inaCurrentA = 0.0f;
static bool  s_inaOk       = false;

inline void ina219Init() {
    // Включаем внутреннюю подтяжку, чтобы пины не ловили наводки, пока датчик не припаян
    pinMode(INA219_SDA, INPUT_PULLUP);
    pinMode(INA219_SCL, INPUT_PULLUP);
    delay(2);

    // Если линия прижата к земле — не запускаем I2C
    if (digitalRead(INA219_SDA) == LOW || digitalRead(INA219_SCL) == LOW) {
        s_inaOk = false;
        return;
    }

    Wire.begin(INA219_SDA, INA219_SCL); // SDA = GPIO4, SCL = GPIO5
    Wire.setTimeOut(20); // Таймаут 20 мс

    Wire.beginTransmission(INA219_ADDR);
    // 0x07FF: диапазон 16V, Gain ±320mV, АЦП 12 бит + аппаратное усреднение 128 выборок
    Wire.write(INA219_REG_CFG);
    Wire.write(0x07);
    Wire.write(0xFF);
    s_inaOk = (Wire.endTransmission() == 0);

    // Если датчик не ответил — отключаем шину I2C, чтобы не тратить ресурсы
    if (!s_inaOk) {
        Wire.end();
    }
}

inline void ina219Update(float gain = 1.0f) {
    if (!s_inaOk) return;

    Wire.beginTransmission(INA219_ADDR);
    Wire.write(INA219_REG_SHUNT);
    if (Wire.endTransmission() != 0) return;

    if (Wire.requestFrom(INA219_ADDR, 2) == 2) {
        uint16_t data = ((uint16_t)Wire.read() << 8) | (uint16_t)Wire.read();
        int16_t raw = (int16_t)data;

        float curr = ((raw * 0.00001f) / INA219_SHUNT_OHM) * INA219_INVERT;

        if (fabsf(curr) < 0.005f) curr = 0.0f;

        s_inaRawA = 0.25f * curr + 0.75f * s_inaRawA;
        s_inaCurrentA = s_inaRawA * gain;
    }
}

inline float ina219GetCurrentA()    { return s_inaCurrentA; }
inline float ina219GetRawCurrentA() { return s_inaRawA; }

#endif
