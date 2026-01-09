UNAME := $(shell uname -s)
ifeq ($(UNAME),Darwin)
    CC := clang++
    BOOST_THREAD := boost_thread
    BOOST_PREFIX := /usr/local/opt/boost
    CFLAGS := -D_XOPEN_SOURCE -I$(BOOST_PREFIX)/include
    LINKFLAGS := -L$(BOOST_PREFIX)/lib -l${BOOST_THREAD}
    LIBFSCLIENT := libfs_client_macos.o
    LIBFSSERVER := libfs_server_macos.o
else
    CC := g++
    BOOST_THREAD := boost_thread
    LINKFLAGS := -l${BOOST_THREAD}
    LIBFSCLIENT := libfs_client.o
    LIBFSSERVER := libfs_server.o
endif

CFLAGS += -g -Wall -std=c++20 -Wno-deprecated-declarations

# Space-separated list of source files for the file server
FS_SOURCES := fs.cpp

# Generate the names of the file server's object files
FS_OBJS := ${FS_SOURCES:.cpp=.o}

all: fs testsample test_forever test_remove_border test_delete_maxpath

# Compile the file server and tag this compilation
#
# Remember to set the CPLUS_INCLUDE_PATH, LIBRARY_PATH, and LD_LIBRARY_PATH
# environment variables to include your Boost installation directory.
fs: ${FS_OBJS} ${LIBFSSERVER}
	@ FS_HEADERS=$$(${CC} ${CFLAGS} -E -H ${FS_SOURCES} 2>&1 > /dev/null | grep '^\.\.* [^/]' | sed 's/^\.* //' | sort -u) ; \
	./autotag.sh ${FS_SOURCES} $${FS_HEADERS} push
	${CC} ${CFLAGS} -o $@ $^ ${LINKFLAGS}

# Compile a client program
testsample: testsample.cpp ${LIBFSCLIENT}
	${CC} ${CFLAGS} -o $@ $^ ${LINKFLAGS}

test_forever: test_forever.cpp ${LIBFSCLIENT}
	${CC} ${CFLAGS} -o $@ $^ ${LINKFLAGS}

test_remove_border: test_remove_border.cpp ${LIBFSCLIENT}
	${CC} ${CFLAGS} -o $@ $^ ${LINKFLAGS}

test_delete_maxpath: test_delete_maxpath.cpp ${LIBFSCLIENT}
	${CC} ${CFLAGS} -o $@ $^ ${LINKFLAGS}

# Generic rules for compiling a source file to an object file
%.o: %.cpp
	${CC} ${CFLAGS} -c $<

clean:
	rm -f ${FS_OBJS} fs testsample test_forever test_remove_border test_delete_maxpath
