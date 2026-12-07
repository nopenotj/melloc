SRC := $(wildcard *.c)
OBJS := $(patsubst %,out/%.o,$(SRC))
CFLAGS := -g

test: $(OBJS)
	gcc $(CFLAGS) $(OBJS) -o $@

out/%.c.o: %.c
	mkdir -p $(@D)
	gcc $(CFLAGS) -c $< -o $@

run: test
	./test

compile_commands.json: makefile main.c
	bear -- make -B a.out
