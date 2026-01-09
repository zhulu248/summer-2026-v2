UNAME := $(shell uname -s)
ifeq ($(UNAME),Darwin)
    CC := clang++
    CFLAGS := -D_XOPEN_SOURCE -Wno-deprecated-declarations
    LIBCPU := libcpu_macos.o
else
    CC := g++
    LIBCPU := libcpu.o
endif

CFLAGS += -g -Wall -std=c++20

# Space-separated list of source files for the thread library
THREAD_SOURCES := cpu.cpp cv.cpp mutex.cpp thread.cpp

# Generate the names of the thread library's object files
THREAD_OBJS := ${THREAD_SOURCES:.cpp=.o}

all: libthread.o testpizza test_unlocking test_memory_alloc

# Compile the thread library and tag this compilation
libthread.o: ${THREAD_OBJS}
	@ THREAD_HEADERS=$$(${CC} ${CFLAGS} -E -H ${THREAD_SOURCES} 2>&1 > /dev/null | grep '^\.\.* [^/]' | sed 's/^\.* //' | sort -u) ; \
	./autotag.sh ${THREAD_SOURCES} $${THREAD_HEADERS} push
	ld -r -o $@ ${THREAD_OBJS}

# Compile an application program
testpizza: testpizza.cpp libthread.o ${LIBCPU}
	${CC} ${CFLAGS} -o $@ $^

test_unlocking: test_unlocking.cpp libthread.o ${LIBCPU}
	${CC} ${CFLAGS} -o $@ $^

test_memory_alloc: test_memory_alloc.cpp libthread.o ${LIBCPU}
	${CC} ${CFLAGS} -o $@ $^

# Generic rules for compiling a source file to an object file
%.o: %.cpp
	${CC} ${CFLAGS} -c $<

clean:
	rm -f ${THREAD_OBJS} libthread.o testpizza test_memory_alloc
