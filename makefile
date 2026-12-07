SRC := $(wildcard *.c)
OBJS := $(patsubst %,out/%.o,$(SRC))
CFLAGS := -g

test: $(OBJS)
	gcc $(CFLAGS) $(OBJS) -o $@

out/%.c.o: %.c
	mkdir -p $(@D)
	gcc $(CFLAGS) -c $< -o $@

clean: 
	rm -rf out test

run: test
	./test

compile_commands.json: makefile $(SRC)
	bear -- make -B test
