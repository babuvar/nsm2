#
#  Makefile for NSM2 corelib
#
#  2019.0319.1858 avoid unnecessary build and copy

ALL = nsmlib2.o nsmparse.o nsmhash.o
LIBS      = 
CC        = gcc
CXX       = g++
OPT = -g
DEPS   = nsm2.h nsmsys2.h nsmlib2.h Makefile
EXTRA_CFLAGS = -shared -fPIC
CFLAGS = $(OPT) $(EXTRA_CFLAGS)

.c.o:
	$(CC) $(CFLAGS) -c $<

.cc.o:
	$(CXX) $(CFLAGS) -c $<

all:: libnsm2_corelib.a libnsm2_corelib.so

install::
	rsync -au libnsm2_corelib.a $(EXTLIBDIR)
	rsync -au libnsm2_corelib.so $(EXTLIBDIR)
	mkdir $(EXTINCDIR)/nsm2 > /dev/null
	rsync -au nsmlib2.h $(EXTINCDIR)/nsm2

clean::
	-rm -f *.o *.a *.so *.bak *~

testparse::
	$(CC) $(OPT) -DTESTPARSE -o testparse nsmparse.c

libnsm2_corelib.a: $(ALL)
	ar r $@ $(ALL)

libnsm2_corelib.so: $(ALL)
	g++ -shared -o $@ $(ALL)

nsmlib2.o: $(DEPS)

nsmhash.o: $(DEPS)

nsmparse.o: $(DEPS) nsmparse.h

