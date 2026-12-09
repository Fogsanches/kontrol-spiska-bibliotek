# Пример Makefile для программы «Контроль списка библиотек».
# В этом примере содержится и разрешённая, и запрещённая библиотеки.
#
# Разрешённые: z (zlib), pthread, m, curl
# Запрещённые: opencv, glfw

APP = demo

CC = c++
CXXFLAGS = -O2 -std=c++17 -Wall
LDFLAGS = -L/usr/local/lib
LDLIBS = -lz -lpthread -lm -lcurl

# а вот тут библиотека, которую запрещено использовать:
LDLIBS += -lopencv
LDLIBS += -lglfw

# строки с комментарием после библиотеки:
LDLIBS += -lssl # случайно добавили запрещённую библиотеку

all: $(APP)

$(APP): main.o util.o
	$(CC) $(CXXFLAGS) main.o util.o $(LDFLAGS) $(LDLIBS) -o $(APP)

main.o: main.cpp
	$(CC) $(CXXFLAGS) -c main.cpp -o main.o

util.o: util.cpp
	$(CC) $(CXXFLAGS) -c util.cpp -o util.o

clean:
	rm -f $(APP) *.o

.PHONY: all clean
