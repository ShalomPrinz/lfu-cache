all:
	gcc -c main.c -o cache.o
	gcc -o cache cache.o

clean:
	rm -f cache.o cache
