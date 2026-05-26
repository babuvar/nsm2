#
#  Makefile for NSM2 b2nsmaccess
#
#  2019.0319.1903 avoid unnecessary build and copy

ALL = libnsmget.o
LIBS      = 
CC        = gcc
CXX       = g++
OPT = -g
DEPS   = nsmget.h Makefile
EXTRA_CFLAGS = -shared -fPIC
CFLAGS = $(OPT) $(EXTRA_CFLAGS)
CXXFLAGS = $(OPT) $(EXTRA_CFLAGS)

.c.o:
	$(CC) $(CFLAGS) -c $<

.cpp.o:
	$(CXX) $(CFLAGS) -c $<

all:: libnsmget.a libnsmget.so

install::
	rsync -au libnsmget.a $(EXTLIBDIR)
	rsync -au libnsmget.so $(EXTLIBDIR)
	mkdir $(EXTINCDIR)/nsm2 > /dev/null
	rsync -au nsmget.h $(EXTINCDIR)/nsm2

clean::
	-rm -f *.o *.a *.so *.bak *~

libnsmget.a: $(ALL)
	ar r libnsmget.a $(ALL)

libnsmget.so: $(ALL)
	g++ -shared -o libnsmget.so $(ALL)

b2nsmaccess.o: $(DEPS)

nsmparse.o: $(DEPS) nsmparse.h


