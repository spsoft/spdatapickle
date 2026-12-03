
#--------------------------------------------------------------------

ifeq ($(origin version), undefined)
	version = 0.5
endif

#--------------------------------------------------------------------

all: build-spxml build-spjson
	$(MAKE) -C spdatapickle

.PHONY: all build-spxml build-spjson check-submodules clean
build-spxml: check-submodules
	$(MAKE) -C spxml libspxml.a

build-spjson: check-submodules
	$(MAKE) -C spjson/spjson libspjson.a

check-submodules:
	@test -f spxml/Makefile && test -f spjson/spjson/Makefile || { \
		echo 'Missing dependencies. Run: git submodule update --init --recursive' >&2; exit 1; }

dist: clean spdatapickle-$(version).src.tar.gz

spdatapickle-$(version).src.tar.gz:
	@find . -type f | grep -v CVS | grep -v .svn | sed s:^./:spdatapickle-$(version)/: > MANIFEST
	@(cd ..; ln -s spdatapickle spdatapickle-$(version))
	(cd ..; tar cvf - `cat spdatapickle/MANIFEST` | gzip > spdatapickle/spdatapickle-$(version).src.tar.gz)
	@(cd ..; rm spdatapickle-$(version))

clean: check-submodules
	$(MAKE) -C spdatapickle clean
	$(MAKE) -C spxml clean
	$(MAKE) -C spjson/spjson clean

