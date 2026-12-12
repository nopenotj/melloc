SRC := $(wildcard *.c)
OBJS := $(patsubst %,out/%.o,$(SRC))
CFLAGS := -g

test: $(OBJS)
	gcc $(CFLAGS) $(OBJS) -o $@

out/libmelloc.a: $(filter-out out/test.c%, $(OBJS))
	ar rcs $@ $^

out/libmelloc.so: melloc.c
	gcc -fPIC -shared -o $@ melloc.c

out/%.c.o: %.c
	mkdir -p $(@D)
	gcc $(CFLAGS) -c $< -o $@

clean: 
	rm -rf out test

run: test
	./test

compile_commands.json: makefile $(SRC)
	bear -- make -B test
