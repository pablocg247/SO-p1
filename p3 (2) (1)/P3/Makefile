CC = gcc
CFLAGS = -g -Wall
OBJ = ejemplo.o path.o listasimple.o openfileslist.o memlist.o procesos.o

.PHONY: all clean static
all: p3

p3: p3.c ejemplo.h procesos.h $(OBJ)
	$(CC) $(CFLAGS) -o $@ p3.c $(OBJ)

static: p3_static

p3_static: p3.c ejemplo.h procesos.h $(OBJ)
	$(CC) $(CFLAGS) -static -o $@ p3.c $(OBJ)

ejemplo.o: ejemplo.c ejemplo.h procesos.h path.h openfileslist.h memlist.h listasimple.h
procesos.o: procesos.c procesos.h ejemplo.h path.h openfileslist.h memlist.h listasimple.h
openfileslist.o: openfileslist.c openfileslist.h listasimple.h
memlist.o: memlist.c memlist.h openfileslist.h listasimple.h
path.o: path.c path.h listasimple.h
listasimple.o: listasimple.c listasimple.h

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f p3 p3_static $(OBJ)
