# Thomas Daley
# September 13, 2021

# A generic build template for C/C++ programs

# executable name
EXE = projet

# C compiler
CC = gcc
# C++ compiler
CXX = g++
# linker
LD = g++

# C flags
CFLAGS = 
# C++ flags
CXXFLAGS = 
# C/C++ flags
CPPFLAGS = -Wall -g -Isrc -Ideps/imgui -Ideps/imgui/backends
# dependency-generation flags
DEPFLAGS = -MMD -MP
# linker flags
LDFLAGS = -L/usr/X11R6/lib
# library flags
LDLIBS = -L$./lib
# Libraries
LIBS = -lglut -lGLU -lGL -lm -lGLEW -lpthread -lassimp

# build directories
BIN = bin
OBJ = obj
SRC = src

SOURCES := $(wildcard $(SRC)/*.c $(SRC)/*.cc $(SRC)/*.cpp $(SRC)/*.cxx)

OBJECTS := \
	$(patsubst $(SRC)/%.c, $(OBJ)/%.o, $(wildcard $(SRC)/*.c)) \
	$(patsubst $(SRC)/%.cc, $(OBJ)/%.o, $(wildcard $(SRC)/*.cc)) \
	$(patsubst $(SRC)/%.cpp, $(OBJ)/%.o, $(wildcard $(SRC)/*.cpp)) \
	$(patsubst $(SRC)/%.cxx, $(OBJ)/%.o, $(wildcard $(SRC)/*.cxx))

# C/C++/ImGui include directories
CPPFLAGS = -Wall -g -Isrc -Ideps/imgui -Ideps/imgui/backends
# ImGui implementation sources
IMGUI_SOURCES = deps/imgui/imgui.cpp deps/imgui/imgui_demo.cpp deps/imgui/imgui_draw.cpp deps/imgui/imgui_tables.cpp deps/imgui/imgui_widgets.cpp deps/imgui/backends/imgui_impl_glut.cpp deps/imgui/backends/imgui_impl_opengl3.cpp
IMGUI_OBJECTS = obj/imgui.o obj/imgui_demo.o obj/imgui_draw.o obj/imgui_tables.o obj/imgui_widgets.o obj/imgui_impl_glut.o obj/imgui_impl_opengl3.o

OBJECTS := $(OBJECTS) $(IMGUI_OBJECTS)

# include compiler-generated dependency rules
DEPENDS := $(OBJECTS:.o=.d)

# compile C source
COMPILE.c = $(CC) $(DEPFLAGS) $(CFLAGS) $(CPPFLAGS) -c -o $@
# compile C++ source
COMPILE.cxx = $(CXX) $(DEPFLAGS) $(CXXFLAGS) $(CPPFLAGS) -c -o $@
# link objects
LINK.o = $(LD) $(LDFLAGS) $(LDLIBS) $(OBJECTS) -o $@ $(LIBS)

.DEFAULT_GOAL = all

.PHONY: all
all: $(BIN)/$(EXE)

$(BIN)/$(EXE): $(SRC) $(OBJ) $(BIN) $(OBJECTS)
	$(LINK.o)

$(SRC):
	mkdir -p $(SRC)

$(OBJ):
	mkdir -p $(OBJ)

$(BIN):
	mkdir -p $(BIN)

$(OBJ)/%.o:	$(SRC)/%.c
	$(COMPILE.c) $<

$(OBJ)/%.o:	$(SRC)/%.cc
	$(COMPILE.cxx) $<

$(OBJ)/%.o:	$(SRC)/%.cpp
	$(COMPILE.cxx) $<

$(OBJ)/%.o:	$(SRC)/%.cxx
	$(COMPILE.cxx) $<

$(OBJ)/imgui.o: deps/imgui/imgui.cpp
	$(COMPILE.cxx) $<

$(OBJ)/imgui_demo.o: deps/imgui/imgui_demo.cpp
	$(COMPILE.cxx) $<

$(OBJ)/imgui_draw.o: deps/imgui/imgui_draw.cpp
	$(COMPILE.cxx) $<

$(OBJ)/imgui_tables.o: deps/imgui/imgui_tables.cpp
	$(COMPILE.cxx) $<

$(OBJ)/imgui_widgets.o: deps/imgui/imgui_widgets.cpp
	$(COMPILE.cxx) $<

$(OBJ)/imgui_impl_glut.o: deps/imgui/backends/imgui_impl_glut.cpp
	$(COMPILE.cxx) $<

$(OBJ)/imgui_impl_opengl3.o: deps/imgui/backends/imgui_impl_opengl3.cpp
	$(COMPILE.cxx) $<

# force rebuild
.PHONY: remake
remake:	clean $(BIN)/$(EXE)

# execute the program
.PHONY: run
run: $(BIN)/$(EXE)
	./$(BIN)/$(EXE)

# remove previous build and objects
.PHONY: clean
clean:
	$(RM) $(OBJECTS)
	$(RM) $(DEPENDS)
	$(RM) $(BIN)/$(EXE)

# remove everything except source
.PHONY: reset
reset:
	$(RM) -r $(OBJ)
	$(RM) -r $(BIN)

-include $(DEPENDS)
