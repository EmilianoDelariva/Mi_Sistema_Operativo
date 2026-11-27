#pragma once
#include "config.h"

enum { DRV_LED_ROJO, DRV_LED_VERDE, DRV_LED_AMA, DRV_BOTON, DRV_POT, DRV_TOTAL };

struct Driver {
  const char* nombre;
  uint8_t     pin;
  bool        salida;     
  bool        analogico;  
};

static Driver drivers[DRV_TOTAL] = {
  {"led_rojo",      PIN_LED_ROJO,     true,  false},
  {"led_verde",     PIN_LED_VERDE,    true,  false},
  {"led_amarillo",  PIN_LED_AMARILLO, true,  false},
  {"boton",         PIN_BOTON,        false, false},
  {"potenciometro", PIN_POT,          false, true }
};

void drv_init() {
  for (int i = 0; i < DRV_TOTAL; i++) {
    if (drivers[i].salida) {
      pinMode(drivers[i].pin, OUTPUT);
      digitalWrite(drivers[i].pin, LOW);
    } else if (!drivers[i].analogico) {
      pinMode(drivers[i].pin, INPUT_PULLUP);
    }
  }
}

int drv_leer(int id) {
  return drivers[id].analogico ? analogRead(drivers[id].pin)
                               : digitalRead(drivers[id].pin);
}

void drv_escribir(int id, int valor) {
  if (drivers[id].salida) digitalWrite(drivers[id].pin, valor ? HIGH : LOW);
}