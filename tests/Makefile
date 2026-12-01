# Host-side tests.
#   rds_template_test - template expansion; needs nothing else:  make -C tests rds_template_test
#   rds_text_test     - the RDS text path; Si4713.cpp logs through libfpp, so build on an FPP box:
#                       make -C tests SRCDIR=/opt/fpp/src && ./tests/rds_text_test
SRCDIR ?= /opt/fpp/src
CXX ?= g++
CC ?= gcc
all: rds_template_test rds_text_test
rds_template_test: rds_template_test.cpp ../src/RDSTemplate.h
	$(CXX) -std=c++17 -Wall -o $@ rds_template_test.cpp
rds_text_test: rds_text_test.cpp ../src/Si4713.cpp ../src/Si4713.h ../src/RDSCharset.h ../src/bitstream.c
	$(CC) -c -o bitstream.o ../src/bitstream.c
	$(CXX) -std=gnu++23 -DNOPCH -I$(SRCDIR) -I../src -Wall -o $@ rds_text_test.cpp ../src/Si4713.cpp bitstream.o -L$(SRCDIR) -lfpp -Wl,-rpath,$(SRCDIR)
clean:
	rm -f rds_template_test rds_text_test bitstream.o
.PHONY: all clean
