# Standalone ADSP-21060 simulator (see sharcsim.cpp).
CXX ?= g++
CXXFLAGS ?= -O2 -g
CXXFLAGS += -std=c++20 -I. -Wall -Wno-unused-function

sharcsim: sharcsim.o sharcops_table.o sharc_dasm.o
	$(CXX) $(CXXFLAGS) -o $@ $^

sharcsim.o: sharcsim.cpp compute_extra.hxx sharc.h emu.h mame/sharcinternal.ipp mame/sharcops.hxx mame/compute.hxx mame/sharc_dasm.h
sharcops_table.o: mame/sharcops_table.cpp sharc.h emu.h
	$(CXX) $(CXXFLAGS) -c -o $@ $<
sharc_dasm.o: mame/sharc_dasm.cpp mame/sharc_dasm.h emu.h
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	rm -f sharcsim *.o
