#include <Wire.h>
#include <U8g2lib.h>
#include <EncButton.h>

// ---------- Дисплей SH1106 128×64 по I2C ----------
U8G2_SH1106_128X64_NONAME_1_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

// ---------- Кнопка (только кнопка — вращение считаем сами) ----------
EncButton btn(4);

// ---------- Таблица квадратуры ----------
const int8_t QUAD[16] = {0,-1,1,0,  1,0,0,-1,  -1,0,0,1,  0,1,-1,0};

volatile int16_t raw = 0;
volatile uint8_t encState = 0;

void encoderISR() {
  uint8_t cur = (digitalRead(2) << 1) | digitalRead(3);
  raw += QUAD[(encState << 2) | cur];
  encState = cur;
}

void setup() {
  Wire.begin();
  Wire.setClock(400000);

  display.begin();
  display.enableUTF8Print();

  btn.setBtnLevel(HIGH);

  // Фиксируем стартовое состояние ДО прерываний
  encState = (digitalRead(2) << 1) | digitalRead(3);

  attachInterrupt(digitalPinToInterrupt(2), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(3), encoderISR, CHANGE);
}

void loop() {
  btn.tick();

  noInterrupts();
  int16_t r = raw;
  interrupts();

  if (r < 0)   { noInterrupts(); raw = 0;   interrupts(); r = 0;   }
  if (r > 180) { noInterrupts(); raw = 180; interrupts(); r = 180; }

  int16_t angle = (r >> 2) * 2;

  if (btn.isClick()) {
    noInterrupts();
    raw = 0;
    encState = (digitalRead(2) << 1) | digitalRead(3);
    interrupts();
    angle = 0;
  }

  static int16_t lastDrawn = -1;
  static uint32_t lastDrawTime = 0;

  // Рисуем полный кадр только при изменении угла и не чаще 10 раз в секунду
  if (angle != lastDrawn && millis() - lastDrawTime >= 100) {
    lastDrawn = angle;
    lastDrawTime = millis();

    display.firstPage();
    do {
      // 1. Подпись — кириллица, 12 px
      display.setFont(u8g2_font_cu12_t_cyrillic);
      display.setCursor(0, 14);
      display.print("Угол");

      // 2. Число — крупный шрифт 32 px (только цифры)
      display.setFont(u8g2_font_logisoso32_tn);
      display.setCursor(4, 54);
      display.print(angle);

      // 3. Градус — кружок вручную, чуть выше
      int16_t x = display.getCursorX();
      display.drawCircle(x + 4, 27, 3);
    } while (display.nextPage());
  }
}
