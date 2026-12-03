
#--------------------------------------------------------------------

CC = gcc
AR = ar cru
CFLAGS = -std=c++03 -Wall -march=native
LDFLAGS = -lstdc++

LINKER = $(CC)
LINT = lint -c
RM = /bin/rm -f

#--------------------------------------------------------------------

CFLAGS += -I../ -I../spjson
LDFLAGS += -L../spxml/ -lspxml -L../spjson/spjson/ -lspjson

LIBOBJS = spdpbase64.o spdpmetainfo.o spdpalloc.o spdpmetautils.o \
		spdatapickle.o spxmlpickle.o spjsonpickle.o sppbpickle.o \
		spxmlrpcpickle.o spdpbuiltin.o spdpbuiltinclass.o

TARGET =  libspdatapickle.a \
		spxml2struct spxml2class testaddrbook testbenchmark

#--------------------------------------------------------------------

all: $(TARGET)

libspdatapickle.a: $(LIBOBJS)
	$(AR) $@ $^

spxml2struct: spxml2struct.o spdpxml.o spdpsyntax.o spdpname.o spdpcode.o
	$(LINKER) $^ -L../spxml -lspxml -lstdc++ -o $@

spxml2class: spxml2class.o spdpxml.o spdpsyntax.o spdpname.o spdpclasscode.o
	$(LINKER) $^ -L../spxml -lspxml -lstdc++ -o $@

spdpbuiltin.cpp: builtin.xml spxml2struct
	./spxml2struct $< .

spdpbuiltinclass.cpp: builtin.xml spxml2class
	./spxml2class $< .

# Each generator writes a pair. Serialize recovery of a missing header
# behind its .cpp so parallel builds never invoke it twice for the pair.
spdpbuiltin.hpp: spdpbuiltin.cpp
	@test -f $@ || ./spxml2struct builtin.xml .
spdpbuiltinclass.hpp: spdpbuiltinclass.cpp
	@test -f $@ || ./spxml2class builtin.xml .

$(LIBOBJS): spdpbuiltin.hpp spdpbuiltinclass.hpp
spxml2struct.o spxml2class.o spdpsyntax.o spdpxml.o spdpcode.o spdpname.o spdpclasscode.o: spdpsyntax.hpp

testaddrbook: dp_xyzaddrbookstruct.o testaddrbook.o dp_xyzaddrbookclass.o libspdatapickle.a
	$(LINKER) $^ $(LDFLAGS) -o $@

testbenchmark: dp_xyzbenchmarkstruct.o testbenchmark.o libspdatapickle.a
	$(LINKER) $^ $(LDFLAGS) -o $@

testaddrbook.o dp_xyzaddrbookclass.o: dp_xyzaddrbookclass.hpp dp_xyzaddrbookstruct.hpp
$(LIBOBJS) testaddrbook.o: spdpmetainfo.hpp
dp_xyzaddrbookstruct.o dp_xyzbenchmarkstruct.o dp_xyzaddrbookclass.o testbenchmark.o testaddrbook.o: spdpbuiltin.hpp spdpbuiltinclass.hpp

testbenchmark.o: dp_xyzbenchmarkstruct.cpp

dp_xyzaddrbookstruct.hpp: dp_xyzaddrbookstruct.cpp
	@test -f $@ || ./spxml2struct addrbook.xml .
dp_xyzaddrbookclass.hpp: dp_xyzaddrbookclass.cpp
	@test -f $@ || ./spxml2class addrbook.xml .

dp_xyzaddrbookstruct.cpp: addrbook.xml spxml2struct
	./spxml2struct $< .

dp_xyzaddrbookclass.cpp: addrbook.xml spxml2class
	./spxml2class $< .

dp_xyzbenchmarkstruct.cpp: benchmark.xml spxml2struct
	./spxml2struct $< .

clean:
	@( $(RM) *.o vgcore.* core core.* $(TARGET) dp_*.?pp )

#--------------------------------------------------------------------

# make rule
%.o : %.c
	$(CC) $(CFLAGS) -c $^ -o $@	

%.o : %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

