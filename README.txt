# Sistema de Chat con FIFOs

Integrantes: José Avello - Álvaro Valdebenito

## Descripción
Sistema de chat en tiempo real que utiliza FIFOs (Pipes) para la comunicación entre procesos en sistemas Unix. Permite a múltiples clientes enviar y recibir mensajes a través de un servidor central con capacidad de reportes.

## Cómo funciona

El sistema consta de tres componentes principales:

1. **Servidor Principal (log)**: Gestiona todas las conexiones de clientes y distribuye los mensajes en formato broadcast
2. **Servidor de Reportes (report)**: Administra el sistema con un control de reportes y expulsión de usuarios
3. **Clientes**: Interfaces de usuario que permiten enviar y recibir mensajes

La comunicación se realiza mediante FIFOs ubicados en /tmp/, donde cada cliente tiene sus propios pipes dedicados para entrada y salida de mensajes.

## Compilación

Ejecute el siguiente comando para compilar todos los componentes:

make all

## Ejecución

Siga estos pasos en TERMINALES SEPARADAS:

### Terminal 1 - Servidor Principal
./log

### Terminal 2 - Servidor de Reportes  
./report

### Terminal 3 - Cliente (puede abrir múltiples terminales para más clientes)
./cliente

## Comandos disponibles en el cliente

- Cualquier texto: Envía un mensaje a todos los usuarios conectados
- exit: Cierra la aplicación del cliente y termina el proceso
- fork: Muestra instrucciones para abrir un nuevo cliente
- report [PID]: Reporta al usuario con el PID especificado

## Estructura de archivos

- cliente.c: Código del cliente
- log.c: Servidor principal  
- log.h: Definiciones y estructuras
- report.c: Servidor de reportes
- Makefile: Sistema de compilación

## Notas importantes

- El servidor principal (log) debe ejecutarse primero
- Los FIFOs se crean automáticamente en /tmp/
- Los usuarios se identifican por su PID
- Límite de 10 reportes antes de la expulsión automática
- Los mensajes se distribuyen a todos los clientes excepto al emisor

## Limpieza

Para eliminar todos los ejecutables y FIFOs:
make clean-all
