#include <Arduino.h>
#include <soc/rtc_io_reg.h>
#include <soc/gpio_struct.h>

// ============= KONFIGURATION =============
#define DAC_PIN 25                 // DAC1 Ausgang (GPIO25)
#define MEASUREMENT_PIN 27         // GPIO für Zeitmessung
#define DAC_VALUE 128              // Konstante DAC-Spannung (~1.65V @ 3.3V)

// Timer-Interval in Mikrosekunden
// Wird unten per Testfall angepasst
volatile uint32_t timer_interval_us = 5;  // 16 µs -> 62.5 kS/s (Timer hat 1 µs Auflösung)

// Statistik
volatile uint32_t dac_update_count = 0;
unsigned long last_print_time = 0;

// ============= INTERRUPT-ROUTINE =============
// Direkte Registerzugriffe: dacWrite()/digitalWrite() sind zu langsam für 60+ kS/s
// und blockieren sonst die CPU (der ESP32 hängt dann nach dem Start).
void IRAM_ATTR onTimer() {
  static bool level = false;

  SET_PERI_REG_BITS(RTC_IO_PAD_DAC1_REG, RTC_IO_PDAC1_DAC, DAC_VALUE, RTC_IO_PDAC1_DAC_S);

  level = !level;
  if (level) GPIO.out_w1ts = (1UL << MEASUREMENT_PIN);
  else       GPIO.out_w1tc = (1UL << MEASUREMENT_PIN);

  dac_update_count++;
}

// ============= SETUP =============
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // Willkommensmeldung
  Serial.println("\n========================================");
  Serial.println("   ESP32 DAC Abtastrate Test v1.0");
  Serial.println("========================================\n");
  
  Serial.println("Betriebsmodus: Timer-gesteuerte DAC-Updates");
  Serial.println("GPIO27 schaltet bei jedem DAC-Update um.\n");
  
  // GPIO-Pins initialisieren
  dacWrite(DAC_PIN, DAC_VALUE);   // aktiviert den DAC einmalig
  pinMode(MEASUREMENT_PIN, OUTPUT);
  digitalWrite(MEASUREMENT_PIN, LOW);
  
  Serial.print("Timer-Interval: ");
  Serial.print(timer_interval_us);
  Serial.println(" us");
  Serial.print("Theoretische f_s: ");
  Serial.print(1000000.0 / timer_interval_us / 1000.0);
  Serial.println(" kS/s");
  Serial.println("GPIO27 wechselt bei jedem Update -> Frequenz dort = f_s / 2");
  Serial.println("Statistik alle 5 Sekunden:\n");
  Serial.flush();
  
  // Timer ganz zuletzt starten
  // Timer 0, Prescaler 80 → 1 µs Auflösung (bei 80 MHz APB-Takt)
  hw_timer_t *timer = timerBegin(0, 80, true);
  timerAttachInterrupt(timer, &onTimer, true);
  timerAlarmWrite(timer, timer_interval_us, true);
  timerAlarmEnable(timer);
  
  last_print_time = millis();
}

// ============= HAUPTSCHLEIFE =============
void loop() {
  unsigned long current_time = millis();
  
  // Statistik alle 5 Sekunden ausgeben
  if (current_time - last_print_time >= 5000) {
    uint32_t current_count = dac_update_count;
    float elapsed_seconds = (current_time - last_print_time) / 1000.0;
    float measured_fs = current_count / elapsed_seconds / 1000.0;  // in kS/s
    
    Serial.print("[");
    Serial.print(current_time / 1000);
    Serial.print("s] ");
    Serial.print("Updates: ");
    Serial.print(current_count);
    Serial.print(" | f_s (seriell gemessen) ≈ ");
    Serial.print(measured_fs, 1);
    Serial.println(" kS/s");
    
    // Vergleich mit Theorie
    float theoretical_fs = 1000000.0 / timer_interval_us / 1000.0;
    Serial.print("       Theoretisch: ");
    Serial.print(theoretical_fs, 1);
    Serial.print(" kS/s | Abweichung: ");
    Serial.print(abs(measured_fs - theoretical_fs) / theoretical_fs * 100.0, 1);
    Serial.println("%\n");
    
    dac_update_count = 0;
    last_print_time = current_time;
  }
  
  // CPU nicht zu 100% lasten
  delay(100);
}

// ============= TEST-VARIANTEN =============
/*
Zum Testen verschiedener Abtastraten, ändere timer_interval_us:

1. KONSERVATIV (62.5 kS/s):  timer_interval_us = 16;
2. MODERAT      (100 kS/s):   timer_interval_us = 10;
3. STANDARD     (125 kS/s):   timer_interval_us = 8;
4. AGGRESSIV    (200 kS/s):   timer_interval_us = 5;
5. MAXIMUM      (250 kS/s):   timer_interval_us = 4;

Nach Änderung: ESP32 neu flashen und im Serial Monitor ablesen!
*/
