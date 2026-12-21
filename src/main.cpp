#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>

U8G2_SH1106_128X64_NONAME_1_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

const uint8_t PIN_A   = 2;   // INT0
const uint8_t PIN_B   = 3;   // INT1
const uint8_t PIN_KEY = 4;

// Таблица квадратуры: индекс = prev<<2 | cur
const int8_t QUAD[16] = {0,-1,1,0, 1,0,0,-1, -1,0,0,1, 0,1,-1,0};

volatile int16_t raw = 0;            // сырые фронты из ISR
volatile uint8_t encState = 0;

void encoderISR() {
  uint8_t cur = (digitalRead(PIN_A) << 1) | digitalRead(PIN_B);
  raw += QUAD[(encState << 2) | cur];
  encState = cur;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_A, INPUT_PULLUP);
  pinMode(PIN_B, INPUT_PULLUP);
  pinMode(PIN_KEY, INPUT_PULLUP);

  Wire.begin();
  Wire.setClock(400000);

  // фиксируем фактическое состояние фаз ДО включения прерываний
  noInterrupts();
  encState = (digitalRead(PIN_A) << 1) | digitalRead(PIN_B);
  interrupts();

  attachInterrupt(digitalPinToInterrupt(PIN_A), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_B), encoderISR, CHANGE);

  display.begin();
}

void loop() {
  // --- обработка кнопки ---
  static bool pressed = false;
  bool keyNow = (digitalRead(PIN_KEY) == LOW);
  if (keyNow && !pressed) {
    noInterrupts();
    raw = 0;                          // сброс и сырых фронтов тоже
    interrupts();
  }
  pressed = keyNow;

  // --- позиция меню из сырых фронтов ---
  int16_t r;
  noInterrupts();
  r = raw;
  interrupts();

  int16_t menu = r >> 2;              // 4 фронта = 1 щелчок
  menu = constrain(menu, -50, 50);

  // --- отрисовка не чаще раза в 100 мс ---
  static uint32_t lastDraw = 0;
  if (millis() - lastDraw >= 100) {
    lastDraw = millis();

    display.firstPage();
    do {
      display.setFont(u8g2_font_10x20_tf);
      display.setCursor(8, 28);
      display.print("Angle: ");
      display.print(menu);
    } while (display.nextPage());
  }
}
