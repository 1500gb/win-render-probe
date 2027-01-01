CCACHE ?= ccache
CCACHE_PREFIX =
ifeq ($(USE_CCACHE),1)
CCACHE_PREFIX = $(CCACHE)
endif
CPP = $(CCACHE_PREFIX) clang++ -m32
CPPFLAGS = -g
INCLUDEDIR = ../../../liblua/include
LIBDIR = ../../../liblua/lib
LIBS = -llua -llualib

all: qc

qc: qc.cc qc.o crc32.o
	$(CPP) -g -o ./qc -I$(INCLUDEDIR) -L$(LIBDIR) qc.o crc32.o $(LIBS)

crc32.o: crc32.cc
	$(CPP) $(CPPFLAGS) -c $< -I$(INCLUDEDIR)

qc.o: qc.cc
	$(CPP) $(CPPFLAGS) -c $< -I$(INCLUDEDIR)

clean:
	rm -f qc qc.o crc32.o
