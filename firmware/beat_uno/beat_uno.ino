// 우노가 PC에서 심전도를 한 점씩 받아 박동을 찾는다. 사람 몸에는 아무것도 연결하지 않는다
// 주고받기(115200bps): PC가 0~254 한 바이트를 보내면 0(없음) 또는 1+몇 점 전(박동)을 돌려준다. 255를 보내면 잰 값 5개(16비트씩)를 돌려주고 처음부터 다시 한다
#define BEAT_K 2      // 360Hz를 2로 나눈 180Hz. 1, 2, 3, 4, 6, 8, 12
#define BEAT_BITS 8   // 8비트 이하
// #define BEAT_TINY  // 배열 없이 24바이트로 하는 방식. 앞의 // 를 지우고 BEAT_K를 3으로 바꾼다
// #define USE_LCD    // LCD 1602를 이을 때 앞의 // 를 지운다
#include "beat.h"
#ifdef USE_LCD
#include <LiquidCrystal.h>
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);  // RS, E, D4, D5, D6, D7
#endif
extern unsigned int __heap_start; extern void *__brkval;
static beat_t beat; static uint32_t led_off, sum_us, count; static uint16_t max_us, min_free = 65535;
static uint16_t free_ram() { char top; return (uint16_t)(&top - (__brkval ? (char *)__brkval : (char *)&__heap_start)); }  // 지금 비어 있는 메모리
static void send16(uint16_t v) { Serial.write((uint8_t)(v & 255)); Serial.write((uint8_t)(v >> 8)); }
static void restart() { beat_init(&beat); sum_us = count = 0; max_us = 0; min_free = 65535; }
void setup() {
  Serial.begin(115200); pinMode(LED_BUILTIN, OUTPUT); restart();
#ifdef USE_LCD
  lcd.begin(16, 2); lcd.print("waiting for ECG");
#endif
}
void loop() {
  if (led_off && millis() > led_off) { digitalWrite(LED_BUILTIN, LOW); led_off = 0; }
  if (!Serial.available()) return;
  uint8_t q = Serial.read();
  if (q == 255) { send16(sizeof(beat_t)); send16(min_free); send16(max_us); send16(count ? (uint16_t)(sum_us / count) : 0); send16(BEAT_K * 256 + BEAT_BITS); restart(); return; }
  uint32_t t = micros(); uint16_t r = beat_push(&beat, q); uint16_t us = (uint16_t)(micros() - t);
  sum_us += us; count++; if (us > max_us) max_us = us; uint16_t f = free_ram(); if (f < min_free) min_free = f;
  Serial.write((uint8_t)(r > 254 ? 254 : r));
  if (r) { digitalWrite(LED_BUILTIN, HIGH); led_off = millis() + 80;
#ifdef USE_LCD
    lcd.setCursor(0, 0); lcd.print("Heart rate      "); lcd.setCursor(0, 1); lcd.print(beat_bpm(&beat)); lcd.print(" bpm   ");
#endif
  }
}
