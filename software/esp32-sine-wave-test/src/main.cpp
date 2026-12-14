
#include <Arduino.h>
#include <math.h>

// ==========================================
// CONFIGURATION
// ==========================================

#define TABLE_SIZE 64

#define DAC_PIN 25
#define DEBUG_PIN 26

// Desired output frequency in Hz
float freqHz = 100.0f;

// ==========================================
// GLOBAL VARIABLES
// ==========================================

uint8_t sineTable[TABLE_SIZE];

uint8_t sampleIndex = 0;

uint32_t lastSampleUs = 0;
uint32_t samplePeriodUs = 0;

bool debugState = false;

// ==========================================
// GENERATE SINE LOOKUP TABLE
// ==========================================

void generateSineTable()
{
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        float angle = 2.0f * PI * i / TABLE_SIZE;

        float sineValue = sinf(angle);

        // Convert sine value (-1 ... +1)
        // into DAC range (0 ... 255)
        sineTable[i] = (uint8_t)(
            127.5f + 127.5f * sineValue
        );
    }
}

// ==========================================
// INITIALIZE DAC
// ==========================================

void initDac()
{
    dacWrite(DAC_PIN, 128);
}

// ==========================================
// INITIALIZE DEBUG OUTPUT
// ==========================================

void initDebugPin()
{
    pinMode(DEBUG_PIN, OUTPUT);

    digitalWrite(DEBUG_PIN, LOW);
}

// ==========================================
// SETUP
// ==========================================

void setup()
{
    Serial.begin(115200);

    delay(500);

    generateSineTable();

    initDac();

    initDebugPin();

    // Calculate required sample rate
    float sampleRate = TABLE_SIZE * freqHz;

    // Calculate sample interval in microseconds
    samplePeriodUs = (uint32_t)(
        1000000.0f / sampleRate + 0.5f
    );

    lastSampleUs = micros();

    // ======================================
    // PRINT DEBUG INFORMATION
    // ======================================

    Serial.println();
    Serial.println("================================");
    Serial.println("ESP32 FUNCTION GENERATOR");
    Serial.println("BUILD MARKER: TEST_800HZ_CHECK");
    Serial.println("================================");

    Serial.printf(
        "Signal frequency: %.2f Hz\n",
        freqHz
    );

    Serial.printf(
        "Sample rate: %.2f Samples/s\n",
        sampleRate
    );

    Serial.printf(
        "Sample interval: %lu us\n",
        (unsigned long)samplePeriodUs
    );

    Serial.println("--------------------------------");
    Serial.println("GPIO25: Sine signal");
    Serial.println("GPIO26: Reference square signal");
    Serial.println("================================");
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop()
{
    if (freqHz <= 0.0f || samplePeriodUs == 0)
    {
        return;
    }

    uint32_t now = micros();

    while ((uint32_t)(now - lastSampleUs) >= samplePeriodUs)
    {
        // Advance the scheduled sample time
        lastSampleUs += samplePeriodUs;

        // Output next sine sample
        dacWrite(DAC_PIN, sineTable[sampleIndex]);

        // Advance lookup table index
        sampleIndex++;

        // Toggle debug pin after half a sine period
        if (sampleIndex == TABLE_SIZE / 2)
        {
            debugState = !debugState;
            digitalWrite(DEBUG_PIN, debugState);
        }

        // End of sine period
        if (sampleIndex >= TABLE_SIZE)
        {
            sampleIndex = 0;

            debugState = !debugState;
            digitalWrite(DEBUG_PIN, debugState);
        }
    }
}
