EE_BIN = costa.elf
EE_OBJS = costa.o
EE_CXXFLAGS = -std=c++17 -O2 -DPS2 -I$(GSKIT)/include
EE_LIBS = -L$(GSKIT)/lib -lgskit -ldmakit -lgskit_toolkit -lpad -lc -lm

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal_cpp
