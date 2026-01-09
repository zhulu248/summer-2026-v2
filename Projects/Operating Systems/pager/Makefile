UNAME := $(shell uname -s)
ifeq ($(UNAME),Darwin)
    CC := clang++
    CFLAGS := -D_XOPEN_SOURCE
    LIBVMAPP := libvm_app_macos.o
    LIBVMPAGER := libvm_pager_macos.o
else
    CC := g++
    LIBVMAPP := libvm_app.o
    LIBVMPAGER := libvm_pager.o
endif

CFLAGS += -g -Wall -fno-builtin -std=c++20

# Space-separated list of source files for the pager
PAGER_SOURCES := pager.cpp

# Generate the names of the pager's object files
PAGER_OBJS := ${PAGER_SOURCES:.cpp=.o}

all: pager testsample test_mix_one_file_same_address test_one_file_one_address

# Compile the pager and tag this compilation
pager: ${PAGER_OBJS} ${LIBVMPAGER}
	@ PAGER_HEADERS=$$(${CC} ${CFLAGS} -E -H ${PAGER_SOURCES} 2>&1 > /dev/null | grep '^\.\.* [^/]' | sed 's/^\.* //' | sort -u) ; \
	./autotag.sh ${PAGER_SOURCES} $${PAGER_HEADERS} push
	${CC} ${CFLAGS} -o $@ $^

# Compile an application program
testsample: testsample.cpp ${LIBVMAPP}
	${CC} ${CFLAGS} -o $@ $^

# Compile an application program
test_mix_one_file_same_address: test_mix_one_file_same_address.4.cpp ${LIBVMAPP}
	${CC} ${CFLAGS} -o $@ $^

test_one_file_one_address: test_one_file_one_address.4.cpp ${LIBVMAPP}
	${CC} ${CFLAGS} -o $@ $^

# Generic rules for compiling a source file to an object file
%.o: %.cpp
	${CC} ${CFLAGS} -c $<

clean:
	rm -f ${PAGER_OBJS} pager testsample
