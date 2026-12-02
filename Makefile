CXX = g++
CXXFLAGS ?= -O3 -fopenmp
TOOL_DIR ?=
DEPFLAGS := -MMD -MP
LDLIBS := -lsfml-graphics -lsfml-window -lsfml-system -luser32 -lcomdlg32
TOOL_PREFIX = $(if $(TOOL_DIR),-B"$(TOOL_DIR)")

SOURCES := main.cpp $(wildcard class/*.cpp) $(wildcard class/GUI/*.cpp)
OBJECTS := $(patsubst %.cpp,build/obj/%.o,$(SOURCES))
DEPS := $(OBJECTS:.o=.d)

.PHONY: all
all: LiquidSimulator.exe

LiquidSimulator.exe: $(OBJECTS)
	$(CXX) $(TOOL_PREFIX) $(CXXFLAGS) -o "$@" $(OBJECTS) $(LDLIBS)

build/obj/%.o: %.cpp
	$(CXX) $(TOOL_PREFIX) $(CXXFLAGS) $(DEPFLAGS) -MF "$(@:.o=.d)" -c "$<" -o "$@"

-include $(DEPS)
