#include <stdio.h>
#include <stdlib.h>  
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <stdbool.h>
#include <sys/select.h>

#define FIFO_CONEX "/tmp/fifo_conexiones"
#define FIFO_REPORT "/tmp/fifo_report"

int main() {
    int pid = getpid();

    // Avisar al servidor con mi pid
    int fd_conex = open(FIFO_CONEX, O_WRONLY);
    if (fd_conex == -1) {
        perror("Error abriendo FIFO_CONEX");
        return 1;
    }
    write(fd_conex, &pid, sizeof(int));
    close(fd_conex);

    // Mis FIFOs (creados por el servidor)
    char fifo_in[64], fifo_out[64];
    sprintf(fifo_in, "/tmp/fifo_cliente_%d_in", pid);
    sprintf(fifo_out, "/tmp/fifo_cliente_%d_out", pid);

    int fd_in, fd_out;
    // anteriormente tenia el problema de que no se ejecutaba los pipes y era por los tiempos que esperaba
    // entonces ahora si no estan "abiertos" los pipes entonces los espera para poder iniciar
    while ((fd_in = open(fifo_in, O_RDWR)) < 0) { usleep(100000); }
    while ((fd_out = open(fifo_out, O_RDWR | O_NONBLOCK)) < 0) { usleep(100000); }

    printf("'exit' -> para cerrar chat  | 'fork' -> para generar un hijo  | 'reportar <pid>' -> reportar \n");

    while (true) {
        fd_set readfds;
        FD_ZERO(&readfds);

        FD_SET(STDIN_FILENO, &readfds); // entrada del usuario
        FD_SET(fd_out, &readfds);       // mensajes del servidor

        int maxfd = (fd_out > STDIN_FILENO) ? fd_out : STDIN_FILENO;

        int activity = select(maxfd + 1, &readfds, NULL, NULL, NULL);
        if (activity < 0) {
            perror("select");
            break;
        }

        // Entrada por teclado
        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            char mensaje[256];
            if (fgets(mensaje, sizeof(mensaje), stdin) == NULL) break;

            mensaje[strcspn(mensaje, "\n")] = 0;

            if (strcmp(mensaje, "exit") == 0) {
                close(fd_out);
                close(fd_in);
                unlink(fifo_in);
                unlink(fifo_out);
                break;
            }
            
            else if(strcmp(mensaje, "fork") == 0){
                pid_t child = fork();

                if(child == 0){
                // child = 0 -> significa que estoy en el hijo
                
                execlp("gnome-terminal", "gnome-terminal", "--", "./cliente", NULL);
                  perror("execlp");
                 _exit(1);
                } else if (child > 0) {
                printf("Cliente %d creó un nuevo cliente en terminal aparte (pid hijo: %d)\n", pid, child);
                 } else {
                 perror("fork");
                }
                continue;
            }
            else if(strncmp(mensaje, "reportar ", 8) == 0) {
                pid_t pid_report = atoi(mensaje + 8);  // toma el número después de "report "
    
                // abrir FIFO_CONEX para enviar reporte al servidor
                int fd_report = open(FIFO_REPORT, O_WRONLY);
                if (fd_report == -1) {
                perror("Error abriendo FIFO_CONEX para report");
                } else {

                write(fd_report, &pid_report, sizeof(pid_report));
                close(fd_report);
                printf("Reporte enviado para el cliente con PID %d\n", pid_report);
    }

    continue;  // no enviar como mensaje normal
}

            write(fd_in, mensaje, strlen(mensaje) + 1);
        }

        // Mensaje desde el servidor
        if (FD_ISSET(fd_out, &readfds)) {
            char buffer[256];
            int n = read(fd_out, buffer, sizeof(buffer));
            if (n > 0) {
                buffer[n] = '\0';
                printf("%s\n", buffer);
            }
        }
    }

    return 0;
}