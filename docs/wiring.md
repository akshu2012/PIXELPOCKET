# PIXELPOCKET Wiring

OLED connections:

- GND -> ESP32 GND
- VCC -> ESP32 3V3
- D0 -> GPIO18
- D1 -> GPIO23
- RES -> GPIO17
- DC -> GPIO16
- CS -> GPIO5

Button:
- One terminal -> GPIO27
- Other terminal -> GND

Firmware uses the internal pull-up.
