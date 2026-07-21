all: 
	gcc shell.c main.c -o shell

clean:
	rm -f shell *.o