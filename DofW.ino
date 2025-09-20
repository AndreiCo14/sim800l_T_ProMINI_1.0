//https://www.drive2.ru/b/465324591942730149
// Возвращает день недели 1 — понедельник, 7 — воскресенье. 0 — если дата задана неправильно
uint8_t day_of_week(uint8_t d, uint8_t m, uint8_t y)
{
  if ((y >= 100) || (m < 1) || (m > 12) || (d < 1) || (d > 31)) return 0; // Контрольки
  uint8_t w = 5 + d; // max 36
  w += y + ((y + 3) >> 2); // max 160
  static const PROGMEM uint8_t month_offset_map[] = {0, 3, 3, 6, 1, 4, 6, 2, 5, 0, 3, 5};
  w += pgm_read_byte(&month_offset_map[m - 1]); // max +6 = 166
  if (((y & 3) == 0) && (m > 2)) w++; // +1 = 167
  if (w > 112) w -= 112;
  if (w > 56) w -= 56;
  if (w > 28) w -= 28;
  if (w > 14) w -= 14;
  if (w > 7) w -= 7;
  return w;
}
