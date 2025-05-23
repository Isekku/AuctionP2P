# Nom de l'exécutable
EXEC = auctionp2p

# Dossiers
SRC_DIR = src
STRUCTURES_DIR = $(SRC_DIR)/structures
REJOINDRE_ENCHERE_DIR = $(SRC_DIR)/rejoindre-enchere
SUPPRESSION_ENCHERE_DIR = $(SRC_DIR)/suppresion-enchere
DEROULEMENT_ENCHERE_DIR = $(SRC_DIR)/deroulement-enchere
FINALISATION_ENCHERE_DIR = $(SRC_DIR)/finalisation-enchere

# Fichiers sources
SRC_FILES = auctionp2p.c \
            $(SRC_DIR)/gestion_code.c \
            $(SRC_DIR)/messages.c \
            $(SRC_DIR)/gestion_envoi_message.c \
            $(REJOINDRE_ENCHERE_DIR)/nouveau-pair.c \
            $(REJOINDRE_ENCHERE_DIR)/pair-deja-present.c \
            $(SUPPRESSION_ENCHERE_DIR)/pair-quittant.c \
            $(SUPPRESSION_ENCHERE_DIR)/pair-encore-present.c \
            $(DEROULEMENT_ENCHERE_DIR)/participant-enchere.c \
            $(DEROULEMENT_ENCHERE_DIR)/superviseur-enchere.c \
            $(FINALISATION_ENCHERE_DIR)/superviseur-warning.c \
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
