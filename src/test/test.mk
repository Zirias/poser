test_MODULES=		lib/core/ipaddr \
			main \
			test

test_BINTYPE=		test
test_PRECFLAGS=		-I.$(PSEP)include
test_DEPS=		posercore
test_LIBS=		posercore

$(call binrules, test)
