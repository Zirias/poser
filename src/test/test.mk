test_MODULES=		lib/core/ipaddr \
			main \
			test

test_PRECFLAGS=		-I.$(PSEP)include
test_DEPS=		posercore
test_LIBS=		posercore
test_LDFLAGS+=		-L$(LIBDIR) -Wl,-rpath=$(LIBDIR)
test_TGTDIR=		$(TESTDIR)
test_BUILDWITH=		buildtest
test_STRIPWITH=		striptest
test_INSTALLWITH=	#

$(call binrules, test)

dotest:		$(test_EXE)
	@$(test_EXE)

.PHONY:	dotest
