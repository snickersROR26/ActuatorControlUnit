#include <Wire.h>
#include <U8g2lib.h>
#include <EncButton.h>

// Дисплей SH1106 128×64 по I2C
U8G2_SH1106_128X64_NONAME_1_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);

// Энкодер: A=2, B=3, кнопка=4
EncButton enc(2, 3, 4);

int16_t angle = 0;   // угол 0…90°, шаг 2° на щелчок

void setup() {
  Wire.begin();
  Wire.setClock(400000);

  enc.setEncReverse(true);   // твоя инверсия направления

  display.begin();
  display.enableUTF8Print(); // явное включение UTF‑8 (на всякий случай)
  display.setFont(u8g2_font_unifont_t_cyrillic);  // один раз здесь
}

void loop() {
  enc.tick();

  // Обработка вращений
  if (enc.right()) {
    angle += 2;
    if (angle > 90) angle = 90;
  }
  if (enc.left()) {
    angle -= 2;
    if (angle < 0) angle = 0;
  }

  // Сброс кнопкой
  if (enc.isClick()) angle = 0;

  // Перерисовка только при изменении угла
  static int16_t lastDrawn = -1;
  if (angle != lastDrawn) {
    lastDrawn = angle;

    display.firstPage();
    do {
      // unifont — самый надёжный по кириллице и содержит символ градуса
      display.setCursor(0, 32);
      display.print("Угол: ");
      display.print(angle);
      int16_t x = display.getCursorX();       // координата после числа
      int16_t y = 32;                          // базовая линия текста
      display.drawCircle(x + 2, y - 12, 2);    // «°» радиусом 2 px над текстом   
    } while (display.nextPage());
  }
}
