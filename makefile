

a.out: main.c
	gcc -g main.c

run: a.out
	./a.out

compile_commands.json: makefile main.c
	bear -- make -B a.out
