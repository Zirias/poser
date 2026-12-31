test_MODULES=		lib/core/ipaddr \
			lib/core/queue \
			main \
			test

test_BINTYPE=		test
test_PRECFLAGS=		-I.$(PSEP)include
test_DEPS=		posercore
test_LIBS=		posercore

$(call binrules, test)
