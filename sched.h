#pragma once
#include "sync.h"

enum Modo { MODO_RR, MODO_PRIO };
Modo modo_sched = MODO_RR;
int  ultimo = 0;                       

void revisar_dormidos() {
  for (int i = 0; i < num_tareas; i++) {
    PCB* t = &tareas[i];
    if (t->estado == BLOQUEADO && t->esperando == NULL && t->despertar != 0 &&
        (int32_t)(ticks - t->despertar) >= 0) {
      t->despertar = 0;
      t->estado = LISTO;
      t->t_listo = ticks;
    }
  }
}


bool hay_mayor_prioridad(PCB* a) {
  for (int i = 0; i < num_tareas; i++)
    if (tareas[i].estado == LISTO && tareas[i].prioridad > a->prioridad) return true;
  return false;
}


PCB* elegir() {
  int mejor = -1;
  for (int k = 1; k <= num_tareas; k++) {         
    int i = (ultimo + k) % num_tareas;
    if (tareas[i].estado != LISTO) continue;
    if (modo_sched == MODO_RR) return &tareas[i];  
    if (mejor < 0 || tareas[i].prioridad > tareas[mejor].prioridad) mejor = i;
  }
  return (mejor < 0) ? NULL : &tareas[mejor];      
}

void verificar_canarios() {
  for (int i = 0; i < num_tareas; i++) {
    PCB* t = &tareas[i];
    if (t->estado != TERMINADO && t->pila && t->pila[PILA_PALABRAS - 1] != CANARIO) {
      Serial.printf("[KERNEL] DESBORDAMIENTO DE PILA en '%s' -> tarea terminada" EOL, t->nombre);
      t->estado = TERMINADO;
    }
  }
}


void os_paso() {
  revisar_dormidos();
  PCB* t = actual;

  bool cambiar = (t == NULL) || (t->estado != EJECUTANDO) || (quantum_restante <= 0);
  if (!cambiar && modo_sched == MODO_PRIO && hay_mayor_prioridad(t)) cambiar = true;

  if (cambiar) {
    if (t != NULL && t->estado == EJECUTANDO) t->estado = LISTO;   // EJECUTANDO -> LISTO
    PCB* n = elegir();
    if (n == NULL) {                
      actual = NULL;
      delay(1);
      return;
    }
    if (n != t) cambios_contexto++; 
    actual = n;
    ultimo = n->id;
    n->estado = EJECUTANDO;         
    quantum_restante = quantum_cfg; 
    if (!n->ya_corrio) { n->ya_corrio = true; n->t_resp = ticks - n->t_listo; }
    n->veces++;
    t = n;
  }

  t->funcion(t);                    
  verificar_canarios();
}