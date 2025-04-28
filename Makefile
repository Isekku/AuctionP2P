# Nom de l'exécutable
EXEC = test

# Dossiers
SRC_DIR = src
STRUCTURES_DIR = $(SRC_DIR)/structures

# Fichiers sources
SRC_FILES = test.c \
            $(SRC_DIR)/messages.c \
            $(STRUCTURES_DIR)/structures-affichage.c \
            $(STRUCTURES_DIR)/structures-fonction.c \
            $(STRUCTURES_DIR)/structures-message.c

# Compilateur et options
CC = gcc
CFLAGS = -Wall -Wextra -std=c11

# Règle par défaut
all: $(EXEC)

# Règle de compilation
$(EXEC): $(SRC_FILES)
	$(CC) $(CFLAGS) -o $(EXEC) $(SRC_FILES)

# Nettoyer l'exécutable
clean:
	rm -f $(EXEC)

# Recompilation complète
re: clean all
