# Linux / macOS / MSYS2:  make   y despues  ./BonAppetit
# Necesita la libreria cliente de MySQL (Linux: libmysqlclient-dev; usa mysql_config).
CXX      ?= g++
CXXFLAGS  = -std=c++17 -O2 -Wall $(shell mysql_config --cflags)
FUENTES   = $(wildcard src/*.cpp src/modelo/*.cpp src/datos/*.cpp src/servicio/*.cpp src/controladores/*.cpp)
OBJETOS   = $(FUENTES:.cpp=.o)
LIBS      = $(shell mysql_config --libs)
ifeq ($(OS),Windows_NT)
  LIBS += -lws2_32
  CXXFLAGS += -D_WIN32_WINNT=0x0A00
endif

BonAppetit: $(OBJETOS)
	$(CXX) -o $@ $(OBJETOS) $(LIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJETOS) BonAppetit BonAppetit.exe

