#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>

#define FIFO_CONEX "/tmp/fifo_conexiones"   // FIFO global (clientes → servidor) fifo "auxiliar" 
                                            // para poder hacer un envio de pid desde el cliente 
                                            // y asi hacer la primera conexion

typedef struct
{   // estructura de los clientes
    int pid;
    char fifo_in[64];
    char fifo_out[64];
    int fd_in;
    int fd_out;
} Cliente;

int num_clientes = 0;
Cliente *clientes = NULL;

// funcion de conexion entre cliente y log
void agregar_cliente(Cliente *nuevo, int pid){ 
// funcion para crear los pipes de comunicacion entre cliente-log

    nuevo->pid = pid;

    sprintf(nuevo->fifo_in, "/tmp/fifo_cliente_%d_in", pid);
    sprintf(nuevo->fifo_out, "/tmp/fifo_cliente_%d_out", pid);

    mkfifo(nuevo->fifo_in, 0666);
    mkfifo(nuevo->fifo_out, 0666);

    nuevo->fd_in = open(nuevo->fifo_in, O_RDONLY | O_NONBLOCK);
    nuevo->fd_out = open(nuevo->fifo_out, O_WRONLY);

    num_clientes++;

    if (nuevo->fd_in < 0 || nuevo->fd_out < 0) {
        perror("Error abriendo fifos del cliente");
    }

    printf("conexion con el log exitosa cliente(%d)\n", pid);
    printf("clientes conectados (%d)\n", num_clientes);
}

// Funcion de manejo de la logica de los mensajes
void procesar_mensaje(int pid_emisor, char *mensaje) {
    char buffer[512];
    int idx_emisor = -1;

    // Buscar el pid del emisor del mensaje
    for (int i = 0; i < num_clientes; i++) {
        if (clientes[i].pid == pid_emisor) {
            idx_emisor = i;
            break;
        }
    }
    if (idx_emisor == -1) {
        fprintf(stderr, "Error: no se encontró cliente con PID %d\n", pid_emisor);
        return;
    }
    // Envio de los mensajes a los clientes
    sprintf(buffer, "-> Cliente (%d): %s", pid_emisor, mensaje);
    for (int i = 0; i < num_clientes; i++) {
        if (i != idx_emisor) {  // enviar a todos menos el emisor
            write(clientes[i].fd_out, buffer, strlen(buffer) + 1);
        }
    }

    printf("Mensaje de %d procesado y enviado a todos los demás clientes.\n", pid_emisor);
}

int main() {
    mkfifo(FIFO_CONEX, 0666);
    int pid_log = getpid();
    printf("Servidor %d esperando clientes...\n", pid_log);

    int fd_conex = open(FIFO_CONEX, O_RDWR | O_NONBLOCK);
    if (fd_conex == -1) {
        perror("Error abriendo FIFO_CONEX");
        return 1;
    }

    while (1) {
        // 1. Revisar si hay nuevos clientes
        int pid_cliente;
        int n = read(fd_conex, &pid_cliente, sizeof(int));
        if (n > 0) {
            clientes = realloc(clientes, (num_clientes + 1) * sizeof(Cliente));
            if (!clientes) {
                perror("Error realloc");
                exit(1);
            }
            agregar_cliente(&clientes[num_clientes], pid_cliente);
        }

        // 2. Revisar mensajes de clientes conectados
        for (int i = 0; i < num_clientes; i++) {
            char buffer[256];
            int m = read(clientes[i].fd_in, buffer, sizeof(buffer));

            if (m == 0) {
                // Cliente desconectado
                close(clientes[i].fd_in);
                close(clientes[i].fd_out);

                printf("Cliente %d desconectado.\n", clientes[i].pid);

                // Mover el último cliente a la posición del desconectado
                clientes[i] = clientes[num_clientes - 1];
                num_clientes--;

                printf("Clientes activos: %d\n", num_clientes);
                i--; // revisar de nuevo la posición actual
                continue;
            }

            if (m > 0) {
                buffer[m] = '\0';
                procesar_mensaje(clientes[i].pid, buffer);
            }
        }

        usleep(100000); // evitar consumo
    }
    close(fd_conex);
    return 0;
}
