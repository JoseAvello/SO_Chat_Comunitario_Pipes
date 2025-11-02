// log.h
#ifndef LOG_H
#define LOG_H

#define FIFO_CONEX "/tmp/fifo_conexiones"


typedef struct {
    int pid;
    char fifo_in[64];
    char fifo_out[64];
} Cliente;

void agregar_cliente(Cliente *nuevo, int pid);
void procesar_mensaje(int pid, char *mensaje);

#endif