CC := gcc
CFLAGS := -std=c99 -Wall -Werror -g -MMD

SRC := src

TARGET := gscc

LIB := build/libgscc.a
LIB_SRCS := $(shell find $(SRC) -type f -name "*.c" ! -name "main.c" 2>/dev/null)
LIB_OBJS := $(patsubst $(SRC)/%.c,build/%.o,$(LIB_SRCS))

TEST_SRCS := $(wildcard test/*.c)
TEST_OBJS := $(patsubst test/%.c,build/test/%.o,$(TEST_SRCS))
TEST := build/gscc-test

CLI_OBJ := build/main.o

.PHONY: all clean test vendor

all: vendor $(LIB) $(TARGET)

$(LIB): $(LIB_OBJS)
	@mkdir -p $(dir $@)
	ar rcs $@ $^

$(TARGET): $(CLI_OBJ) $(LIB)
	$(CC) $(CFLAGS) -o $@ $(CLI_OBJ) $(LIB)

build/%.o: $(SRC)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	@rm -rf build
	@rm -f $(TARGET)

$(TEST): $(TEST_OBJS) $(LIB)
	$(CC) $(CFLAGS) -o $@ $(TEST_OBJS) $(LIB)

build/test/%.o: test/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -iquote $(SRC) -c -o $@ $<

test: $(TARGET) $(TEST)
	$(TEST)

vendor:
	@mkdir -p vendor
	@if [[ ! -f vendor/lockfile ]]; then 												        \
		curl																					\
			-o vendor/DerivedCoreProperties.txt													\
			https://www.unicode.org/Public/UCD/latest/ucd/DerivedCoreProperties.txt; 			\
																								\
		python tools/gen_dcp_table.py;															\
		curl																					\
			-o vendor/DerivedGeneralCategory.txt 												\
  			https://www.unicode.org/Public/UCD/latest/ucd/extracted/DerivedGeneralCategory.txt; \
																								\
		python tools/gen_dgc_table.py;															\
		touch vendor/lockfile;																	\
	fi

-include $(patsubst %.o,%.d,$(LIB_OBJS) $(TEST_OBJS) $(CLI_OBJ))