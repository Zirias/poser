TESTS=		lib/core/ipaddr.c
SOURCES=	main.c test.c $(TESTS)

buildtests:	test

runtests:	test
	./test

test:		$(SOURCES)
	$(CC) -otest $(CFLAGS) $(INCLUDES) -L$(LIBDIR) -Wl,-rpath=$(LIBDIR) \
		$(SOURCES) -lposercore

clean:
	rm -f test

.PHONY:		buildtests runtests clean
