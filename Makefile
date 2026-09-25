#
# Makefile for Draw library
#

ifeq ($(origin CXX), default) # gmake defaults this to g++ instead of c++
	CXX = c++
endif
CXXFLAGS ?= --std=c++11
OPTS ?= -O3 -Wall
DBG_OPTS ?= -DVL_DEBUG -g

PREFIX ?= /usr/local
LIB_DIR = $(PREFIX)/lib
INCLUDE_DIR = $(PREFIX)/include/Draw
OBJ_DIR = obj

DRAW_HEADERS = Draw.hpp VL234f.hpp Colour.hpp Defs.hpp
DRAW_SOURCES = Draw.cpp VL234f.cpp Colour.cpp
DRAW_DEPS    = $(DRAW_HEADERS) Makefile
DRAW_OBJS    = $(DRAW_SOURCES:%.cpp=$(OBJ_DIR)/%.o)
DRAW_DOBJS   = $(DRAW_SOURCES:%.cpp=$(OBJ_DIR)/%.do)

libs: libdraw.a libdrawd.a

all: libs demoSVG demoGL # demoWin

demoSVG: libdrawd.a $(DRAW_DEPS) $(OBJ_DIR)/DemoSVG.o $(OBJ_DIR)/TestDraw.o
	$(CXX) $(CXXFLAGS) $(DBG_OPTS) -o $@ $(OBJ_DIR)/DemoSVG.o $(OBJ_DIR)/TestDraw.o -L. -ldrawd

demoGL: libdrawd.a $(DRAW_DEPS) $(OBJ_DIR)/DemoGL.do $(OBJ_DIR)/TestDraw.do $(OBJ_DIR)/DrawFont.do
	$(CXX) $(CXXFLAGS) $(DBG_OPTS) -o $@ $(OBJ_DIR)/DemoGL.do $(OBJ_DIR)/TestDraw.do $(OBJ_DIR)/DrawFont.do -L. -ldrawd  -L/opt/homebrew/lib -lglfw -framework OpenGL

# Windows/D3D11 demo, for MinGW-w64
demoWin: libdrawd.a $(DRAW_DEPS) $(OBJ_DIR)/DemoWin.do $(OBJ_DIR)/TestDraw.do $(OBJ_DIR)/DrawFont.do
	$(CXX) $(CXXFLAGS) $(DBG_OPTS) -o $@ $(OBJ_DIR)/DemoWin.do $(OBJ_DIR)/TestDraw.do $(OBJ_DIR)/DrawFont.do -L. -ldrawd -ld3d11 -ld3dcompiler -luser32

demoImGui:
	@echo "NOTE: You may need to update IMGUI_DIR in Extra/imgui_glfw_opengl2/Makefile"
	make -C Extra/imgui_glfw_opengl2
	Extra/imgui_glfw_opengl2/example_glfw_opengl2

libdraw.a: $(DRAW_OBJS)
	$(AR) rcs $@ $^

libdrawd.a: $(DRAW_DOBJS)
	$(AR) rcs $@ $^

$(OBJ_DIR):
	mkdir -p $@

$(OBJ_DIR)/%.o: %.cpp $(DRAW_DEPS) | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(OPTS) -c $< -o $@

$(OBJ_DIR)/%.do: %.cpp $(DRAW_DEPS) | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(DBG_OPTS) -c $< -o $@

$(OBJ_DIR)/%.o: Extra/%.cpp $(DRAW_DEPS) | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(OPTS) -I/opt/homebrew/include -I. -c $< -o $@

$(OBJ_DIR)/%.do: Extra/%.cpp $(DRAW_DEPS) | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) $(DBG_OPTS) -I/opt/homebrew/include -I. -c $< -o $@

install: libdraw.a libdrawd.a
	mkdir -p $(LIB_DIR)
	cp libdraw.a libdrawd.a $(LIB_DIR)
	mkdir -p $(INCLUDE_DIR)
	cp $(DRAW_HEADERS) $(INCLUDE_DIR)

clean:
	$(RM) -rf $(OBJ_DIR) *.a *.dSYM demo*
	make -C Extra/imgui_glfw_opengl2 clean
