CCACHE ?= ccache
CCACHE_PREFIX =
ifeq ($(USE_CCACHE),1)
CCACHE_PREFIX = $(CCACHE)
endif
CC = $(CCACHE_PREFIX) clang++
CFLAGS = -m32 -Wall -O2 -pipe -D_THREAD_SAFE -fno-exceptions
CXXFLAGS = -std=c++20

BSD_VERSION = $(shell uname -v 2>&1 | cut -d' ' -f2 | cut -d'.' -f1)
PLATFORM = $(shell file /bin/ls | cut -d' ' -f3 | cut -d'-' -f1)
MYSQL_LIBDIR = 13.0
ifneq ($(filter 14 15,$(BSD_VERSION)),)
MYSQL_LIBDIR = 14.0
endif

BINDIR = .
BIN = $(BINDIR)/libsql.a

INCDIR = -I../libmysql/8.0.33/$(MYSQL_LIBDIR)
LIBDIR =
LIBS =

OBJS = AsyncSQL.o Semaphore.o Tellwait.o Statement.o

default: $(BIN)

$(BIN): $(OBJS)
	@echo "Linking $(BIN)"
	@ar cru $(BIN) $(OBJS) $(LIBS)
	@ranlib $(BIN)
	@chmod 700 $(BIN)

$(OBJS):
#	$(CC) $(CFLAGS) $(CXXFLAGS) $(INCDIR) -c -o $@ $<
#
clean:
	@rm -f *.o
	@rm -f $(BIN)

dep:
	@touch Depend
	$(CC) $(CFLAGS) $(CXXFLAGS) $(INCDIR) -MM *.cpp > Depend

sinclude Depend

%.o: %.cpp
	$(CC) $(CFLAGS) $(CXXFLAGS) $(INCDIR) -c -o $@ $<
