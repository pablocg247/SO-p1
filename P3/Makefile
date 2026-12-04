CC = gcc
CFLAGS = -g -Wall

p3: p3.c ejemplo.h ejemplo.o path.o listasimple.o openfileslist.o memlist.o
	$(CC) -o p3 $(CFLAGS) p3.c  ejemplo.o path.o listasimple.o openfileslist.o memlist.o

static: p3_static

p3_static: p3.c ejemplo.h path.h openfileslist.h memlist.h ejemplo.o path.o listasimple.o openfileslist.o memlist.o
	$(CC) -static -o p3_static $(CFLAGS) p3.c ejemplo.o path.o listasimple.o openfileslist.o memlist.o

ejemplo.o: ejemplo.c ejemplo.h path.h openfileslist.h memlist.h
	$(CC) -c $(CFLAGS) ejemplo.c

openfileslist.o: openfileslist.c openfileslist.h listasimple.h
	$(CC) -c $(CFLAGS) openfileslist.c

memlist.o: memlist.c memlist.h listasimple.h
	$(CC) -c $(CFLAGS) memlist.c

path.o: path.c path.h listasimple.h
	$(CC) -c $(CFLAGS) path.c

listasimple.o: listasimple.c listasimple.h
	$(CC) -c $(CFLAGS) listasimple.c

clean:
	rm -f p3 p3_static *.o
