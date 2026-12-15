CXXFLAGS = -Isrc/winsimple -Isrc/engine -Isrc/FlowManager -MMD -MP -O2
LDLIBS   = -lgdi32 -lgdiplus -luser32 -lole32 -lwinmm

SRC = $(wildcard src/*.cpp src/engine/*.cpp src/FlowManager/*.c)
OBJ = $(addsuffix .o,$(basename $(SRC)))

LDFLAGS = -static

bin/Candivores.exe: $(OBJ)
	g++ $(LDFLAGS) $(OBJ) -o $@ $(LDLIBS)

%.o: %.cpp
	g++ $(CXXFLAGS) -c $< -o $@

%.o: %.c
	g++ $(CXXFLAGS) -c $< -o $@

-include $(OBJ:.o=.d)