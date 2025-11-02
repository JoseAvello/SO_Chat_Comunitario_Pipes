#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>

#define MAX_REPORTES 10
#define FIFO_REPORT "/tmp/fifo_report" // pipe para recibir los reportes

typedef struct {
    pid_t pid;
    int reportes;
} Cliente;

Cliente *clientes = NULL;
int num_clientes = 0;

int buscar_cliente(pid_t pid) {
    for (int i = 0; i < num_clientes; i++) {
        if (clientes[i].pid == pid) return i;
    }
    return -1;
}

void agregar_reporte(pid_t pid) {
    int idx = buscar_cliente(pid);
    if (idx == -1) {
        // Nuevo cliente
        clientes = realloc(clientes, (num_clientes + 1) * sizeof(Cliente));
        if (!clientes) {
            perror("realloc");
            exit(1);
        }
        clientes[num_clientes].pid = pid;
        clientes[num_clientes].reportes = 1;
        num_clientes++;
        printf("Nuevo cliente reportado (%d), total reportes = 1\n", pid);
    } else {
        clientes[idx].reportes++;
        printf("Cliente %d reportado. Total = %d\n", pid, clientes[idx].reportes);

        if (clientes[idx].reportes >= MAX_REPORTES) {
            printf("Cliente %d alcanzó el máximo de reportes. Haciendo kill...\n", pid);
            kill(pid, SIGKILL);
        }
    }
}

int main() {
    // Crear FIFO si no existe
    mkfifo(FIFO_REPORT, 0666);

    printf("Servidor de reportes iniciado. Esperando reportes...\n");

    int fd = open(FIFO_REPORT, O_RDWR | O_NONBLOCK);
    if (fd == -1) {
        perror("open fifo");
        return 1;
    }

    while (1) {
        pid_t pid_recibido;
        int n = read(fd, &pid_recibido, sizeof(pid_recibido));
        if (n > 0) {
            agregar_reporte(pid_recibido);
        } else {
            usleep(100000);
        }
    }

    close(fd);
    return 0;
}