#pragma once
#include <Arduino.h>
#include <Wire.h>

/**
 * BMP180 / BMP085 (I2C 0x77): temperatură și presiune.
 *
 * Calculul e cel din fișa tehnică Bosch, doar cu numere întregi
 * (fără float, ca să ocupe puțin flash).
 * Pe HTCC-AM01: SDA = pin 17 (P0_1), SCL = pin 16 (P0_0).
 */
class Bmp180 {
private:
    static const uint8_t ADDR = 0x77;
    static const uint8_t OSS  = 1;          // supraeșantionare 1: ~7,5 ms, zgomot ~0,05 hPa
    bool ok = false;
    int16_t ac1, ac2, ac3, b1, b2, mb, mc, md;
    uint16_t ac4, ac5, ac6;

    bool rd(uint8_t reg, uint8_t* b, uint8_t n) {
        Wire.beginTransmission(ADDR);
        Wire.write(reg);
        if (Wire.endTransmission() != 0) return false;
        if (Wire.requestFrom(ADDR, n) != n) return false;
        for (uint8_t i = 0; i < n; i++) b[i] = Wire.read();
        return true;
    }

    bool wr(uint8_t reg, uint8_t v) {
        Wire.beginTransmission(ADDR);
        Wire.write(reg);
        Wire.write(v);
        return Wire.endTransmission() == 0;
    }

    static int16_t s16(const uint8_t* c) { return (int16_t)((c[0] << 8) | c[1]); }
    static uint16_t u16(const uint8_t* c) { return (uint16_t)((c[0] << 8) | c[1]); }

public:
    bool begin() {
        Wire.begin();
        uint8_t id = 0;
        if (!rd(0xD0, &id, 1) || id != 0x55) { ok = false; return false; }
        uint8_t c[22];
        if (!rd(0xAA, c, 22)) { ok = false; return false; }
        ac1 = s16(c);      ac2 = s16(c + 2);  ac3 = s16(c + 4);
        ac4 = u16(c + 6);  ac5 = u16(c + 8);  ac6 = u16(c + 10);
        b1  = s16(c + 12); b2  = s16(c + 14);
        mb  = s16(c + 16); mc  = s16(c + 18); md = s16(c + 20);
        ok = true;
        return true;
    }

    bool present() const { return ok; }

    /**
     * Citește senzorul.
     * @param t10 temperatura în zecimi de °C
     * @param pa  presiunea la stație, în Pa
     */
    bool read(int16_t& t10, int32_t& pa) {
        if (!ok) return false;
        uint8_t b[3];

        if (!wr(0xF4, 0x2E)) return false;
        delay(5);
        if (!rd(0xF6, b, 2)) return false;
        int32_t ut = ((int32_t)b[0] << 8) | b[1];

        if (!wr(0xF4, 0x34 + (OSS << 6))) return false;
        delay(8);
        if (!rd(0xF6, b, 3)) return false;
        int32_t up = (((int32_t)b[0] << 16) | ((int32_t)b[1] << 8) | b[2]) >> (8 - OSS);

        int32_t x1 = ((ut - (int32_t)ac6) * (int32_t)ac5) >> 15;
        int32_t x2 = ((int32_t)mc << 11) / (x1 + md);
        int32_t b5 = x1 + x2;
        t10 = (int16_t)((b5 + 8) >> 4);

        int32_t b6 = b5 - 4000;
        x1 = ((int32_t)b2 * ((b6 * b6) >> 12)) >> 11;
        x2 = ((int32_t)ac2 * b6) >> 11;
        int32_t x3 = x1 + x2;
        int32_t b3 = ((((int32_t)ac1 * 4 + x3) << OSS) + 2) >> 2;
        x1 = ((int32_t)ac3 * b6) >> 13;
        x2 = ((int32_t)b1 * ((b6 * b6) >> 12)) >> 16;
        x3 = ((x1 + x2) + 2) >> 2;
        uint32_t b4 = ((uint32_t)ac4 * (uint32_t)(x3 + 32768)) >> 15;
        uint32_t b7 = ((uint32_t)up - (uint32_t)b3) * (uint32_t)(50000 >> OSS);
        int32_t p = (b7 < 0x80000000UL) ? (int32_t)((b7 * 2) / b4) : (int32_t)((b7 / b4) * 2);
        x1 = (p >> 8) * (p >> 8);
        x1 = (x1 * 3038) >> 16;
        x2 = (-7357 * p) >> 16;
        pa = p + ((x1 + x2 + 3791) >> 4);
        return true;
    }
};
