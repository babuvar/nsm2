#
#  Makefile for NSM2 daemon (nsmd2)
#

ALL       = nsmd2 nsminfo2 nsmstat2 killnsm2
LIBS      = 
CC        = gcc
CXX       = g++
OPT       = -g
DEPS      = nsm2.h nsmsys2.h Makefile
EXTRA_CFLAGS =
CFLAGS    = $(OPT) $(EXTRA_CFLAGS)
NSMD2OBJS = nsmd2.o nsmhash.o nsmd2info.o nsmd2stat.o

.c.o:
	$(CC) $(CFLAGS) -c $<

.cc.o:
	$(CXX) $(CFLAGS) -c $<

all:: $(ALL)

install::
	install nsmd2 $(EXTBINDIR)
	install nsminfo2 $(EXTBINDIR)
	install nsmstat2 $(EXTBINDIR)
	install nsm2.h $(EXTINCDIR)/nsm2
	install nsmsys2.h $(EXTINCDIR)/nsm2
clean::
	-rm -f $(ALL) nsmd2-static *.o *.bak *~

# $@ = target, $^ = all dependent files, $< = first dependent file

nsmd2: $(NSMD2OBJS)
	$(CXX) -o $@ $(CFLAGS) $^ $(LIBS)

# make nsmd2-static only CentOS/Scientific Linux release 6
# and fails otherwise
nsmd2-static: $(NSMD2OBJS)
	@grep "release 6" /etc/redhat-release > /dev/null
	$(CXX) -static -o $@ $(CFLAGS) $^ $(LIBS)

nsminfo2: nsminfo2.o nsmhash.o
	$(CXX) -o $@ $(CFLAGS) $^ $(LIBS)

nsmstat2: nsmstat2.o
	$(CXX) -o $@ $(CFLAGS) $^ $(LIBS)

killnsm2: killnsm2.o
	$(CXX) -o $@ $(CFLAGS) $^ $(LIBS)

nsmd2.o: nsmd2.cc $(DEPS)
nsminfo2.o: nsminfo2.cc $(DEPS)
nsmhash.o: nsmhash.c $(DEPS)
nsmstat2.o: nsmstat2.cc $(DEPS)
killnsm2.o: killnsm2.cc $(DEPS)

nsmd2info.o: nsminfo2.cc $(DEPS)
	$(CXX) $(CFLAGS) -DNSMD2INFO -o $@ -c $<

nsmd2stat.o: nsmstat2.cc $(DEPS)
	$(CXX) $(CFLAGS) -DNSMD2STAT -o $@ -c $<

