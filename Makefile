all: cliente log report

cliente: cliente.c
	gcc -o cliente cliente.c

log: log.c log.h
	gcc -o log log.c

report: report.c
	gcc -o report report.c

clean:
	rm -f cliente log report

clean-all: clean
	rm -f /tmp/fifo_*
