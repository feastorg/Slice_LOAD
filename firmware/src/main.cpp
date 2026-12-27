// Slice_LOAD bench test sketch, for steps 5 to 11 of docs/testing.md. It is not the
// product firmware: no calibration, no weight, nothing on I2C.
//
// Serial, 115200 baud, single characters:
//   1 to 4  the channel
//   h, f    a gain of 64 or 128
//   s       10 or 80 readings a second, in turn
// One line for each reading, the code in percent of 2^23:
//   CH1 x128 D2=0 60.02 %
// and once a second, if none comes:
//   CH1 x128 D2=0 NO DATA, D12 stays HIGH
#include <Arduino.h>
#include <avr/wdt.h>
#include <bread_slice_core.h>
#include <bsc_status_led.h>

static const uint8_t ESTOP_PIN = 2;
static const uint8_t INT_PIN = 3;
static const uint8_t SYNC_PIN = 4;
// U2, ADS1234 (data sheet SBAS350G)
static const uint8_t GAIN1 = 6;
static const uint8_t GAIN0 = 7;
static const uint8_t CH_A0 = 8;
static const uint8_t CH_A1 = 9;
static const uint8_t SPEED = 10; // HIGH: 80 readings a second
static const uint8_t PWDN = 11;
static const uint8_t DOUT = 12; // LOW when a reading is ready, then its bits
static const uint8_t SCLK = 13; // stays LOW between readings: HIGH for 0.1 s is standby

// The slowest reading, the first of a channel, takes 0.4 s.
static const unsigned long NO_DATA_MS = 1000;
// The filter needs five readings after a step (8.3.7). A new gain counts as one here.
static const uint8_t UNSETTLED = 4;

// No internal pull-up, as on every Slice. The board drives no load, so a stop only
// shows; readings go on, and so do the characters.
static bsc::EStop estop(ESTOP_PIN, bsc::EStop::NoPullUp);
static bsc::StatusLed statusLed;
static uint8_t channel = 1;
static uint8_t skip = 0;        // readings not to print
static unsigned long lastMs;    // of the last reading or NO DATA line

static void command(char c)
{
    if (c >= '1' && c <= '4')
    {
        channel = c - '0';
        digitalWrite(CH_A0, (channel - 1) & 1);
        digitalWrite(CH_A1, (channel - 1) >> 1);
    }
    else if (c == 'h' || c == 'f')
        digitalWrite(GAIN0, c == 'f');
    else if (c == 's')
        digitalWrite(SPEED, !digitalRead(SPEED));
    else
        return;
    skip = UNSETTLED;
}

// 24 bits, the highest first, two's complement. The 25th clock takes DOUT HIGH until the
// next reading. A 26th would start a calibration.
static long readCode()
{
    unsigned long code = 0;
    for (uint8_t i = 0; i < 25; i++)
    {
        digitalWrite(SCLK, HIGH);
        if (i < 24)
            code = code << 1 | digitalRead(DOUT);
        digitalWrite(SCLK, LOW);
    }
    return (long)(code ^ 0x800000UL) - 0x800000L;
}

// False if the transmit buffer has no room for the longest line: printing never waits.
static bool printState()
{
    if (Serial.availableForWrite() < 45)
        return false;
    Serial.print(F("CH"));
    Serial.print(channel);
    Serial.print(digitalRead(GAIN0) ? F(" x128 D2=") : F(" x64 D2="));
    Serial.print(digitalRead(ESTOP_PIN));
    return true;
}

void setup()
{
    // The flag of a watchdog reset keeps the watchdog on, at 16 ms, whatever
    // wdt_disable() does. Without a bootloader nothing else clears it.
    MCUSR = 0;
    wdt_disable();
    for (uint8_t pin = GAIN1; pin <= SCLK; pin++)
    {
        if (pin == DOUT)
            continue;
        digitalWrite(pin, LOW);
        pinMode(pin, OUTPUT);
    }
    pinMode(DOUT, INPUT_PULLUP); // an open joint reads HIGH: NO DATA, not a value
    // Both go straight to the slot bus, which other Slices share.
    pinMode(INT_PIN, INPUT);
    pinMode(SYNC_PIN, INPUT);
    digitalWrite(GAIN1, HIGH); // for good: a gain of 64 or 128
    digitalWrite(GAIN0, HIGH);
    estop.begin();
    statusLed.begin();
    statusLed.set(bsc::StatusLed::Boot);
    Serial.begin(115200);
    bsc::bootWait(estop, 1000, nullptr);
    // The supplies have long been up: the ADC's start sequence (8.4.5).
    digitalWrite(PWDN, HIGH);
    delay(1);
    digitalWrite(PWDN, LOW);
    delay(1);
    digitalWrite(PWDN, HIGH);
    lastMs = millis();
    wdt_enable(WDTO_1S);
}

void loop()
{
    wdt_reset();
    const unsigned long now = millis();
    estop.poll(now);
    statusLed.set(bsc::StatusLed::stateFor(estop.asserted(), false));

    if (Serial.available())
        command(Serial.read());

    if (digitalRead(DOUT) == LOW)
    {
        const long code = readCode();
        // Still LOW: a dead ADC or a short, and its zeros are no reading.
        if (digitalRead(DOUT) == HIGH)
        {
            lastMs = now;
            if (skip)
                skip--;
            else if (printState())
            {
                Serial.print(' ');
                Serial.print(code / 83886.08); // percent of 2^23
                Serial.println(F(" %"));
            }
            return;
        }
    }
    if (now - lastMs >= NO_DATA_MS)
    {
        lastMs = now;
        if (printState())
        {
            Serial.print(F(" NO DATA, D12 stays "));
            Serial.println(digitalRead(DOUT) ? F("HIGH") : F("LOW"));
        }
    }
}
