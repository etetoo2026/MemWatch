CC      = gcc
CFLAGS  = -shared -fPIC -O2 -g -Wall
LDFLAGS = -ldl -lpthread -rdynamic

all: libmemwatch.so

libmemwatch.so: src/intercept.c src/tracker.c
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -f libmemwatch.so

example: libmemwatch.so
	$(CC) -o test_prog examples/test_prog.c
	LD_PRELOAD=./libmemwatch.so ./test_prog
	cat memwatch.log
