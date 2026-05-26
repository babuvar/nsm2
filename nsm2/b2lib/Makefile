#
#  Makefile for NSM2 b2lib
#
#  2018.0411.1532 main is no longer needed in Makefile
#  2019.0319.1903 avoid unnecessary build and copy

ALL = belle2nsm.o
LIBS      = 
CC        = gcc
CXX       = g++
OPT       = -g -I../corelib
COREDEPS  = ../corelib/nsm2.h ../corelib/nsmlib2.h ../corelib/nsmsys2.h
DEPS      = belle2nsm.h Makefile $(COREDEPS)
CORELIBS  = ../corelib/nsmlib2.o ../corelib/nsmhash.o ../corelib/nsmparse.o
EXTRA_CFLAGS = -shared -fPIC
CFLAGS    = $(OPT) $(EXTRA_CFLAGS)

.c.o:
	$(CC) $(CFLAGS) -c $<

.cc.o:
	$(CXX) $(CFLAGS) -c $<

all:: libnsm2_b2lib.a libnsm2_b2lib.so

libnsm2_b2lib.a: $(ALL)
	ar r $@ $(ALL)

libnsm2_b2lib.so: $(ALL)
	g++ -shared -o $@ $(ALL)

install::
	rsync -au libnsm2_b2lib.a $(EXTLIBDIR)
	rsync -au libnsm2_b2lib.so $(EXTLIBDIR)
	rsync -au belle2nsm.h $(EXTINCDIR)/nsm2

clean::
	-rm -f *.o *.a *.so *.bak *~

belle2nsm.o: $(DEPS)
