#pragma once
#include "config.h"


static uint8_t heap_mem[NUM_BLOQUES][BLOQUE_TAM] __attribute__((aligned(4)));
static bool    bloque_usado[NUM_BLOQUES];

void* os_malloc(size_t n) {
  if (n == 0 || n > BLOQUE_TAM) return NULL;      
  for (int i = 0; i < NUM_BLOQUES; i++) {
    if (!bloque_usado[i]) {                      
      bloque_usado[i] = true;
      memset(heap_mem[i], 0, BLOQUE_TAM);
      return heap_mem[i];
    }
  }
  return NULL;                                   
}

void os_free(void* p) {
  for (int i = 0; i < NUM_BLOQUES; i++) {
    if (p == (void*)heap_mem[i]) { bloque_usado[i] = false; return; }
  }
}

int mem_usados() {
  int c = 0;
  for (int i = 0; i < NUM_BLOQUES; i++) if (bloque_usado[i]) c++;
  return c;
}