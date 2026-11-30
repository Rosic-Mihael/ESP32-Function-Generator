#include <Arduino.h>
#include <driver/i2s.h>
#include <math.h>

// ============= KONFIGURATION =============
// DAC1 (GPIO25) wird über I2S0 + DMA gespeist (I2S_MODE_DAC_BUILT_IN).
// Die Hardware gibt die Samples im festen Takt aus, WLAN stört die Abtastrate nicht.
constexpr uint32_t FS_HZ        = 200000;  // Abtastrate
constexpr uint32_t F_MIN_HZ     = 1;
constexpr uint32_t F_MAX_HZ     = 20000;   // >= 10 Samples pro Periode
constexpr size_t   BLOCK        = 128;     // Samples pro DMA-Block
constexpr size_t   SINE_BITS    = 10;      // Sinus-Tabelle: 1024 Einträge
constexpr size_t   SINE_SIZE    = 1u << SINE_BITS;

enum Wave : uint8_t { SINE, SQUARE, TRIANGLE };

// Werden von loop() geschrieben und vom Generator-Task gelesen
volatile uint32_t g_step = 0;        // Phasenschritt pro Sample (DDS)
volatile Wave     g_wave = SINE;
volatile uint32_t g_freq_hz = 1000;
volatile uint32_t g_samples_sent = 0;

static uint8_t sine_table[SINE_SIZE];

static uint32_t stepForFrequency(uint32_t f_hz) {
  return (uint32_t)(((uint64_t)f_hz << 32) / FS_HZ);
}

static void setFrequency(uint32_t f_hz) {
  f_hz = constrain(f_hz, F_MIN_HZ, F_MAX_HZ);
  g_freq_hz = f_hz;
  g_step = stepForFrequency(f_hz);
}

// ============= GENERATOR-TASK =============
static void generatorTask(void *) {
  static uint16_t buf[BLOCK];
  uint32_t phase = 0;

  for (;;) {
    const uint32_t step = g_step;
    const Wave wave = g_wave;

    for (size_t i = 0; i < BLOCK; i++) {
      uint8_t v;
      switch (wave) {
        case SQUARE:
          v = (phase >> 31) ? 255 : 0;
          break;
        case TRIANGLE: {
          const uint8_t p = phase >> 24;
          v = (p < 128) ? (p * 2) : ((255 - p) * 2 + 1);
          break;
        }
        default:
          v = sine_table[phase >> (32 - SINE_BITS)];
      }
      buf[i] = (uint16_t)v << 8;  // der DAC nimmt die oberen 8 Bit
      phase += step;
    }

    // Blockiert, bis im DMA-Puffer Platz ist -> Takt kommt von der I2S-Hardware
    size_t written = 0;
    i2s_write(I2S_NUM_0, buf, sizeof(buf), &written, portMAX_DELAY);
    g_samples_sent += written / sizeof(uint16_t);
  }
}

// ============= SETUP =============
static void setupDac() {
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_DAC_BUILT_IN);
  cfg.sample_rate = FS_HZ;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_ONLY_RIGHT;  // rechter Kanal = DAC1 = GPIO25
  cfg.communication_format = I2S_COMM_FORMAT_STAND_MSB;
  cfg.intr_alloc_flags = 0;
  cfg.dma_buf_count = 4;
  cfg.dma_buf_len = BLOCK;
  cfg.use_apll = false;
  cfg.tx_desc_auto_clear = false;

  ESP_ERROR_CHECK(i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL));
  ESP_ERROR_CHECK(i2s_set_pin(I2S_NUM_0, NULL));
  ESP_ERROR_CHECK(i2s_set_dac_mode(I2S_DAC_CHANNEL_RIGHT_EN));
}

static void printHelp() {
  Serial.println("Befehle:");
  Serial.println("  f <Hz>                   Frequenz (1 - 20000)");
  Serial.println("  w sine | square | tri    Signalform");
  Serial.println("  ?                        Hilfe");
}

void setup() {
  Serial.begin(115200);
  delay(500);

  for (size_t i = 0; i < SINE_SIZE; i++) {
    sine_table[i] = (uint8_t)lroundf(127.5f + 127.5f * sinf(2.0f * (float)M_PI * i / SINE_SIZE));
  }

  setFrequency(g_freq_hz);
  setupDac();

  Serial.println("\nESP32 Funktionsgenerator (I2S/DMA) - DAC1 an GPIO25");
  Serial.printf("Abtastrate: %u kS/s | Start: Sinus, %u Hz\n", FS_HZ / 1000, (unsigned)g_freq_hz);
  printHelp();

  xTaskCreatePinnedToCore(generatorTask, "generator", 4096, NULL, 5, NULL, 1);
}

// ============= HAUPTSCHLEIFE =============
static void handleCommand(String line) {
  line.trim();
  if (line.isEmpty()) return;

  if (line[0] == 'f' || line[0] == 'F') {
    const long f = line.substring(1).toInt();
    if (f < (long)F_MIN_HZ || f > (long)F_MAX_HZ) {
      Serial.printf("Frequenz ausserhalb %u - %u Hz\n", F_MIN_HZ, F_MAX_HZ);
      return;
    }
    setFrequency((uint32_t)f);
    Serial.printf("Frequenz: %u Hz\n", (unsigned)g_freq_hz);
  } else if (line[0] == 'w' || line[0] == 'W') {
    String name = line.substring(1);
    name.trim();
    name.toLowerCase();
    if (name.startsWith("sin")) g_wave = SINE;
    else if (name.startsWith("sq") || name.startsWith("rech")) g_wave = SQUARE;
    else if (name.startsWith("tri") || name.startsWith("dre")) g_wave = TRIANGLE;
    else { Serial.println("Unbekannte Signalform"); return; }
    Serial.printf("Signalform: %s\n", name.c_str());
  } else {
    printHelp();
  }
}

void loop() {
  static String line;
  static uint32_t last_ms = millis();
  static uint32_t last_count = 0;

  while (Serial.available()) {
    const char c = Serial.read();
    if (c == '\n' || c == '\r') {
      handleCommand(line);
      line = "";
    } else {
      line += c;
    }
  }

  // Alle 5 s die tatsächliche Abtastrate ausgeben (aus den vom DMA abgenommenen Samples)
  const uint32_t now = millis();
  if (now - last_ms >= 5000) {
    const uint32_t count = g_samples_sent;
    const float fs_measured = (count - last_count) / ((now - last_ms) / 1000.0f) / 1000.0f;
    Serial.printf("[%us] f_s (DMA) = %.1f kS/s | Soll %.1f kS/s | Signal %u Hz\n",
                  now / 1000, fs_measured, FS_HZ / 1000.0f, (unsigned)g_freq_hz);
    last_ms = now;
    last_count = count;
  }

  delay(10);
}
