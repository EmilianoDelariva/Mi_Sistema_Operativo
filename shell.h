#pragma once
#include "sched.h"

static char  linea[48];
static int   nlinea = 0;
static void* pruebas[12];    

void cmd_ayuda() {
  Serial.println("Comandos:");
  Serial.println("  ps              tareas, estado y metricas (PCB)");
  Serial.println("  mem             estado del heap");
  Serial.println("  uptime          tiempo, planificador, cambios de contexto");
  Serial.println("  kill N          termina la tarea N");
  Serial.println("  run N           inicia o reinicia la tarea N");
  Serial.println("  sched rr|prio   cambia de planificador");
  Serial.println("  quantum MS      cambia el quantum (Round Robin)");
  Serial.println("  sem             estado de los semaforos");
  Serial.println("  alloc / free N  prueba del gestor de memoria");
  Serial.println("  romper N        simula desbordamiento de pila en tarea N");
  Serial.println("  reset           reinicia las metricas");
  Serial.println("  log on|off      mensajes de las tareas");
}

void cmd_ps() {
  Serial.println("ID NOMBRE    PRIO ESTADO      CPU(ms) ESPERA(ms) RESP(ms) VECES  MOTIVO");
  for (int i = 0; i < num_tareas; i++) {
    PCB* t = &tareas[i];
    const char* motivo = "-";
    if (t->estado == BLOQUEADO) motivo = t->esperando ? t->esperando->nombre : "sleep";
    Serial.printf("%-2d %-9s %-4d %-11s %-7lu %-10lu %-8lu %-6lu %s" EOL,
                  t->id, t->nombre, t->prioridad, NOMBRE_ESTADO[t->estado],
                  (unsigned long)t->t_cpu, (unsigned long)t->t_espera,
                  (unsigned long)t->t_resp, (unsigned long)t->veces, motivo);
  }
}

void cmd_mem() {
  int usados = mem_usados();
  Serial.printf("Heap: %d bloques de %d bytes | usados: %d | libres: %d" EOL,
                NUM_BLOQUES, BLOQUE_TAM, usados, NUM_BLOQUES - usados);
  Serial.print("Mapa: [");
  for (int i = 0; i < NUM_BLOQUES; i++) Serial.print(bloque_usado[i] ? '#' : '.');
  Serial.println("]  (# usado, . libre)");
}

void cmd_uptime() {
  uint32_t medido = ticks - ticks_base;
  if (medido == 0) medido = 1;
  Serial.printf("Uptime: %lu s | Planificador: %s | Quantum: %d ms" EOL,
                (unsigned long)(ticks / 1000),
                modo_sched == MODO_RR ? "Round Robin" : "Prioridades", quantum_cfg);
  Serial.printf("Cambios de contexto: %lu | CPU libre (idle): %lu%%" EOL,
                (unsigned long)cambios_contexto,
                (unsigned long)((uint32_t)idle_ticks * 100 / medido));
}

void cmd_sem() {
  for (int i = 0; i < num_sem; i++)
    Serial.printf("semaforo %-8s valor = %d" EOL, lista_sem[i]->nombre, lista_sem[i]->valor);
}

void cmd_reset() {
  for (int i = 0; i < num_tareas; i++) {
    tareas[i].t_cpu = 0; tareas[i].t_espera = 0; tareas[i].veces = 0;
  }
  idle_ticks = 0;
  ticks_base = ticks;
  cambios_contexto = 0;
  Serial.println("Metricas reiniciadas.");
}

void shell_ejecutar(char* l) {
  char* cmd = strtok(l, " ");
  char* arg = strtok(NULL, " ");
  if (!cmd) return;

  if      (!strcmp(cmd, "ayuda"))  cmd_ayuda();
  else if (!strcmp(cmd, "ps"))     cmd_ps();
  else if (!strcmp(cmd, "mem"))    cmd_mem();
  else if (!strcmp(cmd, "uptime")) cmd_uptime();
  else if (!strcmp(cmd, "sem"))    cmd_sem();
  else if (!strcmp(cmd, "reset"))  cmd_reset();
  else if (!strcmp(cmd, "kill")) {
    if (arg && os_matar(atoi(arg))) Serial.println("Tarea terminada.");
    else Serial.println("Uso: kill N (N valido, el shell no se puede matar)");
  }
  else if (!strcmp(cmd, "run")) {
    if (arg && os_iniciar(atoi(arg))) Serial.println("Tarea iniciada (LISTO).");
    else Serial.println("Uso: run N (solo tareas NUEVO o TERMINADO)");
  }
  else if (!strcmp(cmd, "sched")) {
    if (arg && !strcmp(arg, "rr"))        { modo_sched = MODO_RR;   cmd_reset(); Serial.println("Planificador: Round Robin"); }
    else if (arg && !strcmp(arg, "prio")) { modo_sched = MODO_PRIO; cmd_reset(); Serial.println("Planificador: Prioridades"); }
    else Serial.println("Uso: sched rr  o  sched prio");
  }
  else if (!strcmp(cmd, "quantum")) {
    int q = arg ? atoi(arg) : 0;
    if (q > 0) { quantum_cfg = q; Serial.printf("Quantum = %d ms" EOL, q); }
    else Serial.println("Uso: quantum MS");
  }
  else if (!strcmp(cmd, "alloc")) {
    for (int i = 0; i < 12; i++) {
      if (!pruebas[i]) {
        pruebas[i] = os_malloc(40);
        if (pruebas[i]) Serial.printf("Reservado en ranura %d" EOL, i);
        else Serial.println("SIN MEMORIA: el heap esta lleno");
        return;
      }
    }
    Serial.println("Ranuras de prueba llenas (usa free N)");
  }
  else if (!strcmp(cmd, "free")) {
    int n = arg ? atoi(arg) : -1;
    if (n >= 0 && n < 12 && pruebas[n]) { os_free(pruebas[n]); pruebas[n] = NULL; Serial.println("Liberado."); }
    else Serial.println("Uso: free N (ranura usada)");
  }
  else if (!strcmp(cmd, "romper")) {
    int n = arg ? atoi(arg) : -1;
    if (n >= 0 && n < num_tareas && tareas[n].pila) {
      tareas[n].pila[PILA_PALABRAS - 1] = 0;  
      Serial.println("Canario pisado. El kernel lo detectara.");
    } else Serial.println("Uso: romper N");
  }
  else if (!strcmp(cmd, "log")) {
    os_log = (arg && !strcmp(arg, "on"));
    Serial.println(os_log ? "Log activado" : "Log desactivado");
  }
  else Serial.println("Comando desconocido. Escribe: ayuda");
}

// El shell es una tarea mas del sistema (id 0, prioridad alta)
void tarea_shell(PCB* t) {
  T_BEGIN(t);
  Serial.println(EOL "=== Mini SO en ESP32 listo ===  Escribe: ayuda");
  Serial.print("os> ");
  while (1) {
    while (Serial.available()) {
      int c = Serial.read();
      if (c == 13) continue;                              
      if (c == 10) {                                      
        linea[nlinea] = 0;
        shell_ejecutar(linea);
        nlinea = 0;
        Serial.print("os> ");
      } else if (nlinea < (int)sizeof(linea) - 1) {
        linea[nlinea++] = (char)c;
      }
    }
    T_SLEEP(t, 20);                                       
  }
  T_END(t);
}