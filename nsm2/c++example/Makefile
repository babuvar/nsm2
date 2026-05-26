#
#  Makefile for c++example
#
#  20190221 nakao fix make clean

EXE1 = nsm2sh
EXE2 = client
EXE3 = readdat
EXE4 = simplest

OBJ1 = $(EXE1).o
OBJ2 = $(EXE2).o
OBJ3 = $(EXE3).o
OBJ4 = $(EXE4).o
SRC1 = $(EXE1).cc
SRC2 = $(EXE2).cc
SRC3 = $(EXE3).cc
SRC4 = $(EXE4).cc

LIB1 = -lreadline -ltermcap

TARGETS = $(EXE1) $(EXE2) $(EXE3) $(EXE4) $(EXE5) $(EXE6) $(EXE7) $(EXE8)

LSB = $(shell if [ -f /etc/redhat-release ]; then \
                head -1 /etc/redhat-release; \
              else \
                lsb_release -d; \
              fi |\
              sed -e 's/.*:\t//' \
                  -e 's/^\(.\)[^0-9]*\([0-9]*\).*/\1\2/' \
                  -e 's/U/u/;s/S/sl/')

NSM2 = ..

NSMLIBS = NSM2Node.o \
       $(NSM2)/corelib/nsmlib2.o \
       $(NSM2)/corelib/nsmhash.o \
       $(NSM2)/corelib/nsmparse.o \
       $(NSM2)/b2lib/belle2nsm.o

OPT    = -g
INC    = -I $(NSM2)/corelib -I $(NSM2)/b2lib
CFLAGS = $(OPT) $(INC) $(DVME) $(EXTRA_CFLAGS) -DUSE_READLINE
DEPS   = Makefile NSM2Node.o

.c.o:
	$(CC) $(CFLAGS) -c $<

.cc.o:
	$(CXX) $(CFLAGS) -c $<

all:: $(TARGETS)

clean::
	-rm -f *.o *.bak *~ $(TARGETS)

$(EXE1): $(SRC1) $(DEPS)
	$(CXX) -o $@ $(CFLAGS) $< $(NSMLIBS) -lm $(LIB1)

$(EXE2): $(SRC2) $(DEPS)
	$(CXX) -o $@ $(CFLAGS) $< $(NSMLIBS) -lm

$(EXE3): $(SRC3) $(DEPS)
	$(CXX) -o $@ $(CFLAGS) $< $(NSMLIBS) -lm

$(EXE4): $(SRC4) $(DEPS)
	$(CXX) -o $@ $(CFLAGS) $< $(NSMLIBS) -lm

NSM2Node.o: NSM2Node.h
