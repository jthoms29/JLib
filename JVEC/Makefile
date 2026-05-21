# John Thoms
CC = gcc
CPPFLAGS = -std=c99 -Wall -pedantic -Wextra -fsanitize=address -fsanitize=bounds
CFLAGS = -g -O2

OBJ_DIR=build/obj
LIB_DIR=build/lib
BIN_DIR=build/bin

LIB_NAME= libjvec.a
BIN_NAME= test_jvec

LIB_SRCS = JVEC.c
TEST_SRCS = test.c ../JHELPER.c

LIB_OBJS = $(patsubst %.c,$(OBJ_DIR)/%.o,$(notdir $(LIB_SRCS)))
LIB_OBJS = $(patsubst %.c,$(OBJ_DIR)/%.o,$(notdir $(TEST_SRCS)))

LIB = $(LIB_DIR)/$(LIB_NAME)
BIN = $(BIN_DIR)/$(BIN_NAME)

all: test

clean:
	rm -rf build test

# directories
$(OBJ_DIR) $(LIB_DIR) $(BIN_DIR):
	mkdir -p $@


# local source files
$(OBJ_DIR)/%.o: %.c | $(OBJ_DIR)
	$(CC) -c $(CFLAGS) $(CPPFLAGS) -I. $< -o $@

# parent dir source files
$(OBJ_DIR)/%.o: ../%.c | $(OBJ_DIR)
	$(CC) -c $(CFLAGS) $(CPPFLAGS) -I. $< -o $@

# lib
$(LIB): $(LIB_OBJS) | $(LIB_DIR)
	ar rcs $@ $^

# executable
$(BIN): $(TEST_OBJS) $(LIB) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -I. test.c $(LIB) -lm -o $@

test: $(BIN)
	ln -sf $< $@