# Build do PS2 (PS2SDK). Rode "make" nesta pasta. Gera costa.elf
EE_BIN = costa.elf
EE_OBJS = costa.o
EE_CXXFLAGS = -std=c++17 -O2 -DPS2
EE_LIBS = -lpad -ldmakit -lgskit -lgskit_toolkit -lc -lm

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal_cpp
