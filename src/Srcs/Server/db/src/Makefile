CCACHE ?= ccache
CCACHE_PREFIX =
ifeq ($(USE_CCACHE),1)
CCACHE_PREFIX = $(CCACHE)
endif
CC = $(CCACHE_PREFIX) clang++
CFLAGS = -m32 -march=native -g -Wall -O2 -pipe -fno-rtti -fno-exceptions -pthread -D_THREAD_SAFE
CXXFLAGS = -std=c++20 -Wno-invalid-source-encoding -Wno-deprecated-enum-enum-conversion

BSD_VERSION = $(shell uname -v 2>&1 | cut -d' ' -f2 | cut -d'.' -f1)
PLATFORM = $(shell file /bin/ls | cut -d' ' -f3 | cut -d'-' -f1)
MYSQL_LIBDIR = 13.0
ifneq ($(filter 14 15,$(BSD_VERSION)),)
MYSQL_LIBDIR = 14.0
endif

BINDIR = ..
BIN = $(BINDIR)/db

INCDIR =
LIBDIR =
LIBS =

OBJDIR = .obj

$(shell if [ ! -d $(OBJDIR) ]; then mkdir $(OBJDIR); fi)

# External
INCDIR += -I../../../External/include
LIBDIR += -L../../../External/lib/unix

# MySQL
INCDIR += -I../../libmysql/8.0.33/$(MYSQL_LIBDIR)
LIBDIR += -L../../libmysql/8.0.33/$(MYSQL_LIBDIR)
LIBS += -lmysqlclient -lz

# OpenSSL, CryptoPP
LIBS += -lssl -lcrypto

# Project Library
LIBDIR += -L../../libthecore/lib
LIBS += -lthecore
LIBDIR += -L../../libsql
LIBS += -lsql
LIBDIR += -L../../libpoly
LIBS += -lpoly
LIBDIR += -L../../libgame/lib
LIBS += -lgame

TARGET = $(BIN)

CPPFILE = Config.cpp NetBase.cpp Peer.cpp PeerBase.cpp Main.cpp Lock.cpp DBManager.cpp \
	Cache.cpp LoginData.cpp ClientManager.cpp ClientManagerPlayer.cpp ClientManagerLogin.cpp \
	ClientManagerBoot.cpp ClientManagerParty.cpp ClientManagerGuild.cpp GuildManager.cpp HB.cpp \
	PrivManager.cpp MoneyLog.cpp ItemAwardManager.cpp ClientManagerEventFlag.cpp Marriage.cpp \
	Monarch.cpp BlockCountry.cpp ItemIDRangeManager.cpp ClientManagerHorseName.cpp \
	ProtoReader.cpp CsvReader.cpp

OBJS = $(CPPFILE:%.cpp=$(OBJDIR)/%.o)

default: $(TARGET)

$(TARGET): $(OBJS)
	@echo "Linking $(TARGET)"
	@$(CC) $(CFLAGS) $(CXXFLAGS) $(LIBDIR) $(OBJS) $(LIBS) -o $(TARGET)

$(OBJDIR)/%.o: %.cpp
	@echo "Compiling $<"
	@$(CC) $(CFLAGS) $(CXXFLAGS) $(INCDIR) -c $< -o $@

$(OBJDIR):
	@mkdir $(OBJDIR)

clean:
	@rm -f $(OBJS) $(BINDIR)/db_r*

dep:
	@touch Depend
	makedepend -f Depend $(INCDIR) -I/usr/include/c++/3.3 -I/usr/include/c++/4.2 -p$(OBJDIR)/ $(SRCS) 2> /dev/null

sinclude Depend
