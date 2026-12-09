# Сборка программы «Контроль списка библиотек»
#   make        — собрать sec2
#   make clean  — удалить собранные файлы

CXX ?= c++
CXXFLAGS ?= -std=c++17 -Wall

all: sec2

sec2: main.cpp
	$(CXX) $(CXXFLAGS) main.cpp -o sec2

clean:
	rm -f sec2 sec2.exe

.PHONY: all clean
