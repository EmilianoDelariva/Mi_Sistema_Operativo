#pragma once
#include "kernel.h"

struct Sem {
  int         valor;
  const char* nombre;
};

Sem* lista_sem[8];     // registro de semáforos (para el comando sem)
int  num_sem = 0;

void sem_init(Sem* s, int valor, const char* nombre) {
  s->valor = valor;
  s->nombre = nombre;
  if (num_sem < 8) lista_sem[num_sem++] = s;
}


bool sem_intentar(PCB* t, Sem* s) {
  if (s->valor > 0) {
    s->valor--;
    t->esperando = NULL;
    return true;
  }
  t->estado = BLOQUEADO;
  t->esperando = s;
  return false;
}


void sem_signal(Sem* s) {
  s->valor++;
  for (int i = 0; i < num_tareas; i++) {
    if (tareas[i].estado == BLOQUEADO && tareas[i].esperando == s) {
      tareas[i].estado = LISTO;         
      tareas[i].esperando = NULL;
      tareas[i].t_listo = ticks;
      break;
    }
  }
}