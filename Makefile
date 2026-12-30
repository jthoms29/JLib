CC = gcc
CFLAGS = -g
CPPFLAGS = -O2 -std=c99 -Wall -pedantic -Wextra

OBJ_DIR=build/obj
LIB_DIR=build/lib
BIN_DIR=build/bin

# modules without dependencies
LIB_NO_DEP= JARENA JHASHMAP JHASHSET JHELPER JVEC

LIB_TARGETS = $(patsubst %,$(LIB_DIR)/lib%.a,$(LIB_NO_DEP))
LIB_TARGETS += $(LIB_DIR)/libJTHREAD_IPC.a

TEST_SRCS = $(wildcard tests/*_test.c)
TEST_BINS = $(patsubst tests/%.c,$(BIN_DIR)/%,$(TEST_SRCS))
TEST_TARGETS = $(patsubst $(BIN_DIR)/%, %, $(TEST_BINS))


# installation
PREFIX ?= /usr/local
INSTALL_LIB_DIR = $(DESTDIR)$(PREFIX)/lib
INSTALL_INC_DIR = $(DESTDIR)$(PREFIX)/include/JLib

HEADERS = $(wildcard src/*.h)

.PHONY: all clean links install uninstall
all: $(LIB_TARGETS) links

clean:
	rm -rf build $(TEST_TARGETS)

# directories
$(OBJ_DIR) $(LIB_DIR) $(BIN_DIR):
	mkdir -p $@

# CREATE LIBRARIES ##################################################
# compile obj files
$(OBJ_DIR)/%.o: src/%.c | $(OBJ_DIR)
	$(CC) -c $(CFLAGS) $(CPPFLAGS) -Isrc $< -o $@

# create libs
$(LIB_DIR)/lib%.a: $(OBJ_DIR)/%.o | $(LIB_DIR)
	ar rcs $@ $<

# more specific rule for JTHREAD_IPC, has dependencies
JTHREAD_IPC_OBJS = \
	$(OBJ_DIR)/JTHREAD_IPC.o \
	$(OBJ_DIR)/JVEC.o \
	$(OBJ_DIR)/JHASHMAP.o

$(LIB_DIR)/libJTHREAD_IPC.a: $(JTHREAD_IPC_OBJS) | $(LIB_DIR)
	ar rcs $@ $^

# CREATE TEST FILES ####################################################
$(BIN_DIR)/%_test: tests/%_test.c $(LIB_TARGETS) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) -Isrc $< \
	-L$(LIB_DIR) \
	-lJARENA \
	-lJHASHMAP \
	-lJHASHSET \
	-lJHELPER \
	-lJVEC \
	-lJTHREAD_IPC \
	-o $@


# shell loop to create test symlinks
links: $(TEST_BINS)
	@for f in $(TEST_BINS); do \
		name=$$(basename $$f); \
		ln -sfT $$f $$name; \
	done

# make installation dirs if don't exist,
# copy a files into installation dir
# copy h files into include dir
install: $(LIB_TARGETS)
	install -d $(INSTALL_LIB_DIR) $(INSTALL_INC_DIR)  
	install -m 644 $(LIB_TARGETS) $(INSTALL_LIB_DIR)/
	install -m 644 $(HEADERS) $(INSTALL_INC_DIR)/

uninstall:
	rm -f $(addprefix $(INSTALL_LIB_DIR)/,$(notdir $(LIB_TARGETS)))
	rm -f $(addprefix $(INSTALL_INC_DIR)/,$(notdir $(HEADERS)))
	rmdir $(INSTALL_INC_DIR)