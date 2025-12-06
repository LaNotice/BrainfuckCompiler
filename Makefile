all: bfi clean

bfi: interpreter.c array.c err.c compiler.c
	gcc -c interpreter.c array.c err.c compiler.c
	gcc -Wall interpreter.o array.o err.o compiler.o -o bfi main.c

clean:
	rm *.o
