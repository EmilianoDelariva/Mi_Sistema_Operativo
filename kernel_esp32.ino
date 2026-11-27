#include "config.h"
#include "mem.h"
#include "drivers.h"
#include "kernel.h"
#include "sync.h"
#include "sched.h"
#include "shell.h"


#define N_BUF 5
int buf[N_BUF];
int p_in = 0, p_out = 0;
Sem s_vacios, s_llenos, s_mutex;


void tarea_led(PCB* t) {
  T_BEGIN(t);
  while (1) {
    t->v[0] = !t->v[0];
    drv_escribir(DRV_LED_ROJO, t->v[0]);
    T_SLEEP(t, 500);
  }
  T_END(t);
}


void tarea_boton(PCB* t) {
  T_BEGIN(t);
  while (1) {
    if (drv_leer(DRV_BOTON) == LOW) {           
      t->v[0] = !t->v[0];
      drv_escribir(DRV_LED_VERDE, t->v[0]);
      t->v[1]++;
      if (os_log) Serial.printf("[BOTON] pulsacion #%d" EOL, (int)t->v[1]);
      while (drv_leer(DRV_BOTON) == LOW) {     
        T_SLEEP(t, 20);
      }
    }
    T_SLEEP(t, 20);
  }
  T_END(t);
}


void tarea_prod(PCB* t) {
  T_BEGIN(t);
  while (1) {
    t->v[0] = drv_leer(DRV_POT);               
    T_SEM_WAIT(t, &s_vacios);                 
    T_SEM_WAIT(t, &s_mutex);                  
    buf[p_in] = t->v[0];
    p_in = (p_in + 1) % N_BUF;
    T_YIELD(t);                                 
    sem_signal(&s_mutex);                       
    sem_signal(&s_llenos);                     
    T_SLEEP(t, 300);
  }
  T_END(t);
}


void tarea_cons(PCB* t) {
  T_BEGIN(t);
  while (1) {
    T_SEM_WAIT(t, &s_llenos);                   
    T_SEM_WAIT(t, &s_mutex);
    t->v[0] = buf[p_out];
    p_out = (p_out + 1) % N_BUF;
    T_YIELD(t);
    sem_signal(&s_mutex);
    sem_signal(&s_vacios);                     
    if (os_log) Serial.printf("[CONSUMIDOR] dato = %d" EOL, (int)t->v[0]);
    drv_escribir(DRV_LED_AMA, t->v[0] > 3000);  
    T_SLEEP(t, 1000);                           
  }
  T_END(t);
}


void tarea_carga(PCB* t) {
  T_BEGIN(t);
  while (1) {
    for (t->v[0] = 0; t->v[0] < 100000; t->v[0]++) {
      t->v[1] = t->v[1] + t->v[0] * 3;
      if (t->v[0] % 2000 == 0) { T_YIELD(t); }
    }
    t->v[2]++;
  }
  T_END(t);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  drv_init();

  sem_init(&s_vacios, N_BUF, "vacios");   
  sem_init(&s_llenos, 0,     "llenos");   
  sem_init(&s_mutex,  1,     "mutex");   

  os_crear_tarea("shell", tarea_shell, 4);   
  os_crear_tarea("led",   tarea_led,   1);  
  os_crear_tarea("boton", tarea_boton, 3);   
  os_crear_tarea("prod",  tarea_prod,  2);   
  os_crear_tarea("cons",  tarea_cons,  2);   
  os_crear_tarea("carga", tarea_carga, 1);   

  for (int i = 0; i <= 4; i++) os_iniciar(i);   
  timer_iniciar();                              
}

void loop() {
  os_paso();   
}