# All drivers, one driver or the drivers of one board.  Works with bsd make
# and GNU make.  What each driver does is in its own Makefile;
# tools/drivers.sh knows which of its targets to call.

BOARD=		all
DRIVERS=	wifi bluetooth audio soc rp1 fan
RUN=		MAKE="$(MAKE)" sh tools/drivers.sh

all: build

help:
	@echo "make                     build every driver (as on FreeBSD, needs /usr/src/sys)"
	@echo "make wifi                build one: $(DRIVERS)"
	@echo "make BOARD=pi5           build the drivers of one board: pi5 pi4 pi3 zero2w pi2"
	@echo "make install BOARD=pi5   build and install them (as root)"
	@echo "make test                host tests of every driver, common/ and tools/"
	@echo "make clean               remove build output"

build:
	@$(RUN) build $(BOARD)

$(DRIVERS):
	@$(RUN) build $@

install:
	@$(RUN) install $(BOARD)

test: test-tools
	@$(RUN) test $(BOARD)

test-tools:
	@sh tests/test_drivers.sh
	@sh tests/test_makefiles.sh
	@sh tests/test_versions.sh
	@(cd common/tests && $(MAKE) coverage)

clean:
	@$(RUN) clean $(BOARD)

.PHONY: all help build install test test-tools clean $(DRIVERS)
