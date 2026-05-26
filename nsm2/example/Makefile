#
#  Makefile for NSM2 example clients
#

EXE1 = client
EXE2 = client_sig
EXE3 = master
EXE4 = readdat
EXE5 = anonymous
EXE6 = bridge
EXE7 = nsmget
EXE8 =
EXE9 =

LIB1 = calc_crc32.o
LIB2 = calc_crc32.o
LIB3 = calc_crc32.o -lreadline -ltermcap
LIB4 = 
LIB5 = 
LIB6 = 
LIB7 = ../nsmget/libnsmget.o
LIB8 = 
LIB9 = 

OBJ1 = $(EXE1).o
OBJ2 = $(EXE2).o
OBJ3 = $(EXE3).o
OBJ4 = $(EXE4).o
OBJ5 = $(EXE5).o
OBJ6 = $(EXE6).o
OBJ7 = $(EXE7).o
OBJ8 = $(EXE8).o
OBJ9 = $(EXE9).o

SRC1 = $(EXE1).cc
SRC2 = $(EXE2).cc
SRC3 = $(EXE3).cc
SRC4 = $(EXE4).cc
SRC5 = $(EXE5).cc
SRC6 = $(EXE6).cc
SRC7 = $(EXE7).cc
SRC8 = $(EXE8).cc
SRC9 = $(EXE9).cc

ALL = $(EXE1) $(EXE2) $(EXE3) $(EXE4) $(EXE5) $(EXE6) $(EXE7) $(EXE8) $(EXE9)

NSM2 = ..

NSMLIBS = \
       $(NSM2)/corelib/nsmlib2.o \
       $(NSM2)/corelib/nsmhash.o \
       $(NSM2)/corelib/nsmparse.o \
       $(NSM2)/b2lib/belle2nsm.o

OPT    = -g
INC    = -I $(NSM2)/corelib -I $(NSM2)/b2lib
CFLAGS = $(OPT) $(INC) $(DVME) $(EXTRA_CFLAGS) -DUSE_READLINE
DEPS   = Makefile calc_crc32.o

.c.o:
	$(CC) $(CFLAGS) -c $<

.cc.o:
	$(CXX) $(CFLAGS) -c $<

all:: $(ALL)

clean::
	-rm -f *.o *.bak *~ $(ALL)

$(EXE1): $(SRC1) $(DEPS)
	$(CXX) -o $@ $(CFLAGS) $< $(NSMLIBS) -lm $(LIB1)

$(EXE2): $(SRC2) $(DEPS)
	$(CXX) -o $@ $(CFLAGS) $< $(NSMLIBS) -lm $(LIB2)

$(EXE3): $(SRC3) $(DEPS)
	$(CXX) -o $@ $(CFLAGS) $< $(NSMLIBS) -lm $(LIB3)

$(EXE4): $(SRC4) $(DEPS)
	$(CXX) -o $@ $(CFLAGS) $< $(NSMLIBS) -lm $(LIB4)

$(EXE5): $(SRC5) $(DEPS)
	$(CXX) -o $@ $(CFLAGS) $< $(NSMLIBS) -lm $(LIB5)

$(EXE6): $(SRC6) $(DEPS)
	$(CXX) -o $@ $(CFLAGS) $< $(NSMLIBS) -lm $(LIB6)

$(EXE7): $(SRC7) $(DEPS)
	$(CXX) -o $@ $(CFLAGS) $< $(NSMLIBS) -lm $(LIB7)

$(EXE8): $(SRC8) $(DEPS)
	$(CXX) -o $@ $(CFLAGS) $< $(NSMLIBS) -lm $(LIB8)

$(EXE9): $(SRC9) $(DEPS)
	$(CXX) -o $@ $(CFLAGS) $< $(NSMLIBS) -lm $(LIB9)

calc_crc32.o: calc_crc32.cc
