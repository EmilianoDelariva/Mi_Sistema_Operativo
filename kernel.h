#pragma once
#include "config.h"
#include "mem.h"


enum Estado { NUEVO, LISTO, EJECUTANDO, BLOQUEADO, TERMINADO };
const char* NOMBRE_ESTADO[] = {"NUEVO", "LISTO", "EJECUTANDO", "BLOQUEADO", "TERMINADO"};

struct Sem;  


struct PCB {
  uint8_t   id;
  char      nombre[10];
  Estado    estado;
  uint8_t   prioridad;       
  void    (*funcion)(PCB*);  
  uint16_t  pc;             
  int32_t   v[4];            
  uint32_t* pila;           
  uint32_t  despertar;       
  Sem*      esperando;       
  uint32_t  t_cpu;          
  uint32_t  t_espera;        
  uint32_t  t_listo;        
  uint32_t  t_resp;          
  bool      ya_corrio;
  uint32_t  veces;           
};

PCB  tareas[MAX_TAREAS];
int  num_tareas = 0;
PCB* volatile actual = NULL;          

volatile uint32_t ticks = 0;        
volatile uint32_t idle_ticks = 0;    
volatile int      quantum_restante = 0;
uint32_t ticks_base = 0;             
uint32_t cambios_contexto = 0;
int      quantum_cfg = QUANTUM_MS;
bool     os_log = true;              


void IRAM_ATTR onTick() {
  ticks++;
  if (quantum_restante > 0) quantum_restante--;   
  PCB* a = actual;
  if (a != NULL && a->estado == EJECUTANDO) a->t_cpu++;
  else idle_ticks++;
  for (int i = 0; i < num_tareas; i++)
    if (tareas[i].estado == LISTO) tareas[i].t_espera++;
}

hw_timer_t* timer_tick = NULL;

void timer_iniciar() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  timer_tick = timerBegin(1000000);                 
  timerAttachInterrupt(timer_tick, &onTick);
  timerAlarm(timer_tick, TICK_US, true, 0);
#else
  timer_tick = timerBegin(0, 80, true);              
  timerAttachInterrupt(timer_tick, &onTick, true);
  timerAlarmWrite(timer_tick, TICK_US, true);
  timerAlarmEnable(timer_tick);
#endif
}


int os_crear_tarea(const char* nombre, void (*f)(PCB*), uint8_t prio) {
  if (num_tareas >= MAX_TAREAS) return -1;
  PCB* t = &tareas[num_tareas];
  memset(t, 0, sizeof(PCB));
  t->id = num_tareas;
  strncpy(t->nombre, nombre, 9);
  t->funcion = f;
  t->prioridad = prio;
  t->estado = NUEVO;                                
  t->pila = (uint32_t*) os_malloc(BLOQUE_TAM);       
  if (t->pila) t->pila[PILA_PALABRAS - 1] = CANARIO;  
  num_tareas++;
  return t->id;
}

bool os_iniciar(int id) {                             
  if (id < 0 || id >= num_tareas) return false;
  PCB* t = &tareas[id];
  if (t->estado != NUEVO && t->estado != TERMINADO) return false;
  t->pc = 0;
  memset(t->v, 0, sizeof(t->v));
  t->esperando = NULL;
  t->despertar = 0;
  t->t_cpu = 0; t->t_espera = 0; t->t_resp = 0;
  t->ya_corrio = false; t->veces = 0;
  t->t_listo = ticks;
  if (t->pila) t->pila[PILA_PALABRAS - 1] = CANARIO;
  t->estado = LISTO;
  return true;
}

void os_dormir(PCB* t, uint32_t ms) {                 
  t->despertar = ticks + ms;
  t->esperando = NULL;
  t->estado = BLOQUEADO;
}

void os_terminar(PCB* t) { t->estado = TERMINADO; }

bool os_matar(int id) {                             
  if (id <= 0 || id >= num_tareas) return false;
  tareas[id].estado = TERMINADO;
  tareas[id].esperando = NULL;
  return true;
}

#define T_BEGIN(t)       switch ((t)->pc) { case 0:
#define T_END(t)         } (t)->pc = 0; os_terminar(t); return;
#define T_YIELD(t)       do { (t)->pc = __LINE__; return; case __LINE__:; } while (0)
#define T_SLEEP(t, ms)   do { os_dormir((t), (ms)); (t)->pc = __LINE__; return; case __LINE__:; } while (0)
#define T_SEM_WAIT(t, s) do { (t)->pc = __LINE__; case __LINE__: if (!sem_intentar((t), (s))) return; } while (0)