// The firmware on a model of U2, the ADS1234 (data sheet SBAS350G).
#include <Arduino.h>
#include <math.h>
#include <string.h>
#include "check.h"
#include "../../src/main.cpp"

enum { STOP = 2, G1 = 6, G0, A0_, A1_, RATE, PD, DO, CK };

// ---- The ADC. Times are in 0.1 ms.
static double bridge[4];         // A+ to A- in units of the reference, 5 V
static enum { Works, StaysHigh, StaysLow } adc = Works;
static bool running, ready;
static long shift;
static int clocks, unsettled;
static double readyAt;
static unsigned long pdAt[4];    // the last changes of PWDN, the newest first
static int pdChanges;
static bool overClocked, highOutsideRead;
static double period() { return hostLevel[RATE] ? 125 : 1000; }
static void look() // DRDY/DOUT falls when a reading is ready
{
    if (adc != Works)
        hostLevel[DO] = adc == StaysHigh;
    else if (!running)
        hostLevel[DO] = HIGH;
    else if (!ready && hostMs * 10 >= readyAt)
    {
        const int ch = hostLevel[A1_] * 2 + hostLevel[A0_];
        const int gain = hostLevel[G1] ? hostLevel[G0] ? 128 : 64 : hostLevel[G0] ? 2 : 1;
        double x = bridge[ch] * 2 * gain;
        if (unsettled)
        {
            unsettled--;
            x = -0.77;
        }
        shift = x >= 1 ? 0x7FFFFF : x < -1 ? -0x800000 : lround(x * 0x7FFFFF);
        ready = true;
        clocks = 0;
        hostLevel[DO] = LOW;
        readyAt += period();
    }
}
static void onWrite(uint8_t pin, int before, int level)
{
    if (before == level)
        return;
    if (pin == PD)
    {
        memmove(pdAt + 1, pdAt, sizeof pdAt - sizeof *pdAt);
        pdAt[0] = hostMs;
        pdChanges++;
        running = level;
        ready = false;
        unsettled = 0;
        readyAt = hostMs * 10 + (hostLevel[RATE] ? 525 : 4018);
    }
    if (pin == A0_ || pin == A1_)
    {
        ready = false; // DOUT goes HIGH until the new channel has settled
        hostLevel[DO] = HIGH;
        readyAt = hostMs * 10 + (hostLevel[RATE] ? 510 : 4010);
    }
    if (pin == G0 || pin == G1 || pin == RATE)
        unsettled = 4;
    if (pin == CK && level == HIGH && ready && adc == Works)
    {
        clocks++;
        overClocked |= clocks > 25;
        hostLevel[DO] = clocks > 24 ? HIGH : shift >> (24 - clocks) & 1;
        if (clocks == 25)
            ready = false;
    }
    else if (pin == CK && level == HIGH && adc == Works)
        overClocked = true;
    look();
}

// ---- The start: LOW before a pin is an output.
static bool startLow = true;
static void onMode(uint8_t pin, int mode)
{
    if (mode == OUTPUT)
        startLow &= hostLevel[pin] == LOW;
}

static bool led(int r, int g, int b)
{
    const uint8_t *f = bsc_host_led_frame; // green, red, blue
    return f[0] == g && f[1] == r && f[2] == b;
}
static std::string run(int ms)
{
    Serial.out.clear();
    while (ms--)
    {
        hostMs++;
        look();
        loop();
        highOutsideRead |= hostLevel[CK]; // 0.1 s of it would be standby
    }
    return Serial.out;
}
static std::string send(const char *s, int ms)
{
    Serial.in += s;
    return run(ms);
}
static int count(const std::string &s, const char *what)
{
    int n = 0;
    for (size_t at = 0; (at = s.find(what, at)) != std::string::npos; at++)
        n++;
    return n;
}
// Every line is this one, and there are lo to hi of them.
static bool only(const std::string &out, const char *line, int lo, int hi)
{
    const int n = count(out, line);
    const bool ok = n >= lo && n <= hi && (size_t)n * strlen(line) == out.size();
    if (!ok)
        printf("%d of [%s] in [%s]\n", n, line, out.substr(0, 300).c_str());
    return ok;
}

int main()
{
    hostOnWrite = onWrite;
    hostOnMode = onMode;
    for (int p = G1; p <= CK; p++) // open pins
        hostLevel[p] = HIGH;
    hostLevel[PD] = LOW; // R18

    // Power-up with J1 pin 6 open: a stop.
    static bool blue = true; // all through the boot wait
    static bool asleep = true;
    hostOnRead = [] {
        blue = blue && led(0, 0, 50);
        asleep = asleep && !hostLevel[PD] && !hostLevel[CK];
    };
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
    hostOnRead = nullptr;
    CHECK(blue && led(0, 0, 50));
    CHECK(asleep);
    CHECK(startLow);
    CHECK(Serial.baud == 115200);
    CHECK(estop.asserted()); // the boot wait sampled the line

    // PWDN goes HIGH, LOW and HIGH, 1 ms apart, long after the supplies are up.
    CHECK(pdChanges == 3 && hostLevel[PD] == HIGH);
    CHECK(pdAt[2] >= 1000 && pdAt[1] - pdAt[2] == 1 && pdAt[0] - pdAt[1] == 1);

    // The watchdog went off before anything else, and came on after the wait.
    CHECK(hostWdtWentOff && hostWdtOffFirst);
    CHECK(hostWdtOn && hostWdtTimeout == WDTO_1S && hostWdtOnMs >= 1000);

    // The pins. The LED's D5 is set in its own header.
    for (int p = 0; p < 22; p++)
    {
        const bool in = p == STOP || p == 3 || p == 4;
        CHECK(hostMode[p] == (in ? INPUT : p == DO ? INPUT_PULLUP : p >= G1 && p <= CK ? OUTPUT : -1));
    }
    CHECK(hostLevel[G1] && hostLevel[G0] && !hostLevel[A0_] && !hostLevel[A1_] && !hostLevel[RATE]);

    // The test bridge of step 7 on CH1, and something else on each other channel. No line
    // before the first reading: 0.4 s is no missing ADC.
    bridge[0] = 4.7 / 2004.7;
    bridge[1] = -0.001;
    bridge[2] = 0.002;
    bridge[3] = 1;
    hostWdtResets = 0;
    CHECK(run(390).empty());
    CHECK(only(run(1000), "CH1 x128 D2=0 60.02 %\r\n", 9, 11));
    CHECK(only(run(1000), "CH1 x128 D2=0 60.02 %\r\n", 10, 10));
    CHECK(hostWdtResets == 2390); // every pass
    CHECK(led(50, 0, 0));

    // h, f and s, in a stop: only settled readings, and the first within a second.
    CHECK(only(send("h", 1000), "CH1 x64 D2=0 30.01 %\r\n", 5, 7));
    CHECK(hostLevel[G1] && !hostLevel[G0]);
    CHECK(only(send("f", 1000), "CH1 x128 D2=0 60.02 %\r\n", 5, 7));
    CHECK(only(send("s", 1000), "CH1 x128 D2=0 60.02 %\r\n", 60, 76));
    CHECK(only(run(1000), "CH1 x128 D2=0 60.02 %\r\n", 79, 81));
    CHECK(only(send("s", 1000), "CH1 x128 D2=0 60.02 %\r\n", 5, 15));
    CHECK(only(run(1000), "CH1 x128 D2=0 60.02 %\r\n", 10, 10));

    // The channels, each with its own name, and the first line within a second.
    CHECK(only(send("2", 1500), "CH2 x128 D2=0 -25.60 %\r\n", 6, 9));
    CHECK(only(send("3", 1500), "CH3 x128 D2=0 51.20 %\r\n", 6, 9));
    CHECK(only(send("4", 1500), "CH4 x128 D2=0 100.00 %\r\n", 6, 9)); // an open wire
    bridge[3] = -1;
    CHECK(only(run(1000), "CH4 x128 D2=0 -100.00 %\r\n", 9, 10));
    bridge[3] = 0;
    CHECK(only(run(1000), "CH4 x128 D2=0 0.00 %\r\n", 9, 10));
    bridge[3] = -1.0 / 0x7FFFFF / 256; // one count below zero
    CHECK(only(run(1000), "CH4 x128 D2=0 -0.00 %\r\n", 9, 10));
    CHECK(only(send("1", 1500), "CH1 x128 D2=0 60.02 %\r\n", 6, 9));
    // A line end and any other character change nothing.
    CHECK(only(send("\r\n05aSH", 1000), "CH1 x128 D2=0 60.02 %\r\n", 10, 10));

    // Released: green once the line has been high for the debounce time.
    hostLevel[STOP] = HIGH;
    run(20);
    CHECK(led(50, 0, 0));
    run(20);
    CHECK(led(0, 25, 0));
    CHECK(only(run(1000), "CH1 x128 D2=1 60.02 %\r\n", 10, 10));
    // Pressed: red in the same pass, and the readings go on.
    hostLevel[STOP] = LOW;
    run(1);
    CHECK(led(50, 0, 0));
    CHECK(only(run(1000), "CH1 x128 D2=0 60.02 %\r\n", 10, 10));

    // An ADC that does not answer has a line of its own, once a second, never a number.
    // D12 stuck LOW gives 24 zeros, which would read 0 %.
    adc = StaysHigh;
    CHECK(only(run(5000), "CH1 x128 D2=0 NO DATA, D12 stays HIGH\r\n", 4, 5));
    adc = StaysLow;
    CHECK(only(run(5000), "CH1 x128 D2=0 NO DATA, D12 stays LOW\r\n", 5, 5));
    hostLevel[STOP] = HIGH;
    run(30);
    CHECK(led(0, 25, 0));

    // A full transmit buffer: no wait, no half a line, and readings after it.
    adc = Works;
    ready = false;
    readyAt = hostMs * 10;
    run(500);
    Serial.room = 44;
    CHECK(run(1000).empty());
    Serial.room = 63;
    CHECK(only(run(1000), "CH1 x128 D2=1 60.02 %\r\n", 10, 10));

    CHECK(!overClocked && !highOutsideRead);
    CHECK(pdChanges == 3);
    return checkReport("test_firmware");
}
