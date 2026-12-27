// Host stand-in for the Arduino core: the calls the firmware makes, no more.
// A test sets the pins and the clock and reads what the firmware printed.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string>

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2

// millis() returns hostMs and then adds hostMsStep, so a wait loop can end.
inline unsigned long hostMs = 0;
inline unsigned long hostMsStep = 0;
inline int hostLevel[22]; // what digitalRead sees, and the last digitalWrite
// The last pinMode, -1 before the first.
inline int hostMode[22] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                           -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
inline void (*hostOnRead)() = nullptr;
inline void (*hostOnWrite)(uint8_t pin, int before, int level) = nullptr;
inline void (*hostOnMode)(uint8_t pin, int mode) = nullptr;

inline unsigned long millis() { const unsigned long t = hostMs; hostMs += hostMsStep; return t; }
inline void delay(unsigned long ms) { hostMs += ms; }
inline void pinMode(uint8_t pin, uint8_t mode)
{
    if (hostOnMode)
        hostOnMode(pin, mode);
    hostMode[pin] = mode;
}
inline int digitalRead(uint8_t pin)
{
    if (hostOnRead)
        hostOnRead();
    return hostLevel[pin];
}
inline void digitalWrite(uint8_t pin, uint8_t level)
{
    const int before = hostLevel[pin];
    hostLevel[pin] = level;
    if (hostOnWrite)
        hostOnWrite(pin, before, level);
}

#define F(s) (s)

class HardwareSerial
{
public:
    std::string in, out;
    unsigned long baud = 0;
    int room = 63; // what availableForWrite() says
    void begin(unsigned long b) { baud = b; }
    int available() { return (int)in.size(); }
    int read()
    {
        if (in.empty())
            return -1;
        const int c = (unsigned char)in[0];
        in.erase(0, 1);
        return c;
    }
    int availableForWrite() { return room; }
    void print(const char *s) { out += s; }
    void print(char c) { out += c; }
    void print(int v) { out += std::to_string(v); }
    void print(double v)
    {
        char b[32];
        snprintf(b, sizeof b, "%.2f", v);
        out += b;
    }
    void println(const char *s) { out += s, out += "\r\n"; }
};
inline HardwareSerial Serial;
