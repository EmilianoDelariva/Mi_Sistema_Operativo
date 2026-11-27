#pragma once
#include <Arduino.h>

#define EOL "\n"

#define PIN_LED_ROJO      27
#define PIN_LED_VERDE     25
#define PIN_LED_AMARILLO  26
#define PIN_BOTON         14
#define PIN_POT           34


#define MAX_TAREAS   8     
#define QUANTUM_MS   20    
#define TICK_US      1000   


#define BLOQUE_TAM     64                
#define NUM_BLOQUES    16                
#define PILA_PALABRAS  (BLOQUE_TAM / 4)   
#define CANARIO        0xDEADBEEF         