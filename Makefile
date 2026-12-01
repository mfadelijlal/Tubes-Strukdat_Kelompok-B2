CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Iinclude -Ilibs -Ilibs/imgui $(shell pkg-config --cflags sdl2 2>/dev/null || echo "-I/usr/include/SDL2")
LDFLAGS = $(shell pkg-config --libs sdl2 2>/dev/null || echo "-lSDL2")
ifeq ($(shell uname -s 2>/dev/null),Linux)
LDFLAGS += -ldl
endif

TARGET = bin/kamus_app
SRC_DIRS = src libs/imgui

SRCS = src/main.cpp \
       src/Dictionary.cpp \
       src/EggEvents.cpp \
       src/Engine.cpp \
       src/UiTheme.cpp \
       src/WebUi.cpp \
       libs/imgui/imgui.cpp \
       libs/imgui/imgui_draw.cpp \
       libs/imgui/imgui_tables.cpp \
       libs/imgui/imgui_widgets.cpp \
       libs/imgui/imgui_impl_sdl2.cpp \
       libs/imgui/imgui_impl_sdlrenderer2.cpp

OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "=========================================================="
	@echo "Build Sukses! Jalankan aplikasi dengan: ./bin/kamus_app"
	@echo "atau ketik: make run"
	@echo "=========================================================="

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	@./$(TARGET)

clean:
	rm -rf bin $(OBJS)

.PHONY: all run clean
