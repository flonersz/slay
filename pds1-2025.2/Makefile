# Compilador e flags
CC = gcc
CFLAGS = -Wall -Wextra -g
LIBS = -lallegro -lallegro_image -lallegro_primitives -lallegro_font -lm

# Arquivos (SEM game_logic.o)
TARGET = game.out
OBJS = main.o renderer.o utils.o

# Target padrão
all: $(TARGET)

# Target principal
game: $(TARGET)

# Compilação do executável
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LIBS)

# Compilação de cada arquivo objeto
main.o: main.c structs.h renderer.h utils.h constants.h
	$(CC) $(CFLAGS) -c main.c

renderer.o: renderer.c renderer.h structs.h utils.h constants.h
	$(CC) $(CFLAGS) -c renderer.c

utils.o: utils.c utils.h
	$(CC) $(CFLAGS) -c utils.c

# Limpeza
clean:
	rm -f $(OBJS) $(TARGET)

# Target para executar
run: game
	./$(TARGET)

# Phony targets
.PHONY: game clean run all