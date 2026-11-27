# Mini Sistema Operativo en ESP32 (Kernel Didáctico)

Kernel didáctico desarrollado desde cero en C/C++ para ESP32 sin utilizar tareas ni semáforos de FreeRTOS.

## Estructura del Repositorio y Módulos
Para compilar en Arduino IDE, los 8 archivos del kernel deben permanecer juntos dentro de la carpeta `kernel_esp32/`. Su correspondencia modular es la siguiente:

| Módulo Conceptual | Archivo en `kernel_esp32/` |
| :--- | :--- |
| **Kernel (`kernel/`)** | `kernel.h` |
| **Planificador (`sched/`)** | `sched.h` |
| **Memoria (`mem/`)** | `mem.h` |
| **Sincronización (`sync/`)** | `sync.h` |
| **Drivers (`drivers/`)** | `drivers.h` |
| **Shell (`shell/`)** | `shell.h` |
| **Aplicación y Tareas** | `kernel_esp32.ino` |
| **Configuración** | `config.h` |

## Conexiones de Hardware (ESP32)
| Componente | Pin ESP32 | Detalle |
| :--- | :---: | :--- |
| LED Rojo | GPIO 27 | Pin 27 -> Resistencia 220 Ω -> LED (+) -> GND |
| LED Verde | GPIO 25 | Pin 25 -> Resistencia 220 Ω -> LED (+) -> GND |
| LED Amarillo | GPIO 26 | Pin 26 -> Resistencia 220 Ω -> LED (+) -> GND |
| Botón | GPIO 14 | Un extremo a Pin 14 y el otro a GND (`INPUT_PULLUP`) |
| Potenciómetro | GPIO 34 | Extremos a 3V3 y GND; pin central a Pin 34 (ADC1) |

## Compilación y Carga
1. Abrir `kernel_esp32/kernel_esp32.ino` en Arduino IDE 2.x con el paquete `esp32 by Espressif Systems` instalado.
2. Seleccionar **Placa > ESP32 Dev Module** y el puerto COM correspondiente.
3. Presionar **Subir** y abrir el **Monitor Serie** a **115200 baudios** (Nueva línea).
4. Escribir `ayuda` para ver los comandos.

## Enlace al Video
Ver archivo `video.txt` o sección 7 de `docs/Reporte_Final.pdf`.
