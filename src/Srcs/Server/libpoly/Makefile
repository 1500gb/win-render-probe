CCACHE ?= ccache
CCACHE_PREFIX =
ifeq ($(USE_CCACHE),1)
CCACHE_PREFIX = $(CCACHE)
endif
CC = $(CCACHE_PREFIX) clang++
CFLAGS = -m32 -Wall -O2 -pipe -fno-exceptions -fno-rtti
CXXFLAGS = -std=c++20

BINDIR = .
BIN = $(BINDIR)/libpoly.a

INCDIR =
LIBDIR =
LIBS =

OBJS = Base.o Poly.o SymTable.o Symbol.o

default: $(BIN)

$(BIN): $(OBJS)
	@echo "Linking $(BIN)"
	@ar cru $(BIN) $(OBJS) $(LIBS)
	@ranlib $(BIN)
	@chmod 700 $(BIN)

$(OBJS):
	$(CC) $(CFLAGS) $(CXXFLAGS) $(INCDIR) -c -o $@ $<

clean:
	@rm -f *.o
	@rm -f $(BIN)

dep:
	@touch Depend
	$(CC) $(CFLAGS) $(CXXFLAGS) $(INCDIR) -MM *.cc > Depend

sinclude Depend
