CC     = gcc
CFLAGS = -O2 -Wall -Wextra

all: libfirst.so libsecond.so prog1 prog2

libfirst.so: first.c contracts.h
	$(CC) $(CFLAGS) -fPIC -shared -o $@ first.c -lm

libsecond.so: second.c contracts.h
	$(CC) $(CFLAGS) -fPIC -shared -o $@ second.c -lm

prog1: prog1.c contracts.h libfirst.so
	$(CC) $(CFLAGS) -o $@ prog1.c -L. -lfirst -Wl,-rpath,'$$ORIGIN'

prog2: prog2.c
	$(CC) $(CFLAGS) -o $@ prog2.c -ldl

clean:
	rm -f *.so prog1 prog2
