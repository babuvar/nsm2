#
# Makefile for top level git repository for NSM2
#
# targets are bin/nsmd2 bin/nsminfo2 lib/*.so lib/*.a include/*.h
#
# revisions
#  20190221 nakao first version
#  20190524 nakao add: nsmstat2
#  20191002 nakao fix: bin/nsmstat2
#  20191115 nakao add: nsmd2-static
#  20191127 nakao mod: nsmd2-static only for sl6
#  20200507 nakao add: killnsm2

BINS=bin/nsmd2 bin/nsminfo2 bin/nsmstat2 bin/killnsm2
SOLIBS=lib/libnsm2_b2lib.so lib/libnsm2_corelib.so lib/libnsmget.so
INCLUDES=include/belle2nsm.h include/nsm2.h include/nsmlib2.h \
         include/nsmparse.h include/nsmget.h

TARGETS=$(BINS) $(SOLIBS) $(INCLUDES)

# build once, then install only updated files
all:
	(cd nsm2 ; make --no-print-directory)
	for dir in bin lib include ; do \
	  [ -d $$dir ] || mkdir $$dir ; \
	done
	for target in $(TARGETS) ; do \
	  make --no-print-directory $$target ; \
	done

clean:
	(cd nsm2 ; make --no-print-directory clean)
	(cd nsm2/c++example ; rm -f client nsm2sh readdat simplest)
	rm -f bin/* lib/* include/*
	rm -f *~
	@echo rmdir bin lib include
	@[ -d bin     ] && rmdir bin     || true
	@[ -d lib     ] && rmdir lib     || true
	@[ -d include ] && rmdir include || true

static: bin/nsmd2-static

bin/nsmd2-static: nsm2/daemon/nsmd2-static
	@[ -f $< ] && install -p $< $@ || true

# make nsmd2-static works only for sl6, otherwise just ignore the error
nsm2/daemon/nsmd2-static:
	-(cd nsm2/daemon ; make nsmd2-static)

bin/nsmd2: nsm2/daemon/nsmd2
	install -p $< $@

bin/nsminfo2: nsm2/daemon/nsminfo2
	install -p $< $@

bin/nsmstat2: nsm2/daemon/nsmstat2
	install -p $< $@

bin/killnsm2: nsm2/daemon/killnsm2
	install -p $< $@

lib/libnsm2_corelib.so: nsm2/corelib/libnsm2_corelib.so
	install -p -m 644 $< $@
	install -p -m 644 nsm2/corelib/libnsm2_corelib.a lib/

lib/libnsm2_b2lib.so: nsm2/b2lib/libnsm2_b2lib.so
	install -p -m 644 $< $@
	install -p -m 644 nsm2/b2lib/libnsm2_b2lib.a lib/

lib/libnsmget.so: nsm2/nsmget/libnsmget.so
	install -p -m 644 $< $@
	install -p -m 644 nsm2/nsmget/libnsmget.a lib/

include/nsm2.h	    : nsm2/corelib/nsm2.h
	install -p -m 644 $< $@

include/nsmlib2.h   : nsm2/corelib/nsmlib2.h
	install -p -m 644 $< $@

include/nsmparse.h  : nsm2/corelib/nsmparse.h
	install -p -m 644 $< $@

include/belle2nsm.h : nsm2/b2lib/belle2nsm.h
	install -p -m 644 $< $@

include/nsmget.h    : nsm2/nsmget/nsmget.h
	install -p -m 644 $< $@

