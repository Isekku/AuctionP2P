# Nom de l'exécutable
EXEC = auctionp2p

# Dossiers
SRC_DIR = src
STRUCTURES_DIR = $(SRC_DIR)/structures
REJOINDRE_ENCHERE_DIR = $(SRC_DIR)/rejoindre-enchere
SUPPRESSION_ENCHERE_DIR = $(SRC_DIR)/suppresion-enchere
DEROULEMENT_ENCHERE_DIR = $(SRC_DIR)/deroulement-enchere
FINALISATION_ENCHERE_DIR = $(SRC_DIR)/finalisation-enchere
CONSENSUS_DIR = $(SRC_DIR)/consensus
GESTION_PAIR_PERDU = $(SRC_DIR)/gestion-pair-perdu
BUILD_DIR = build

# Compilateur et options
CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -I./include -g

# Fichiers sources
SRC_FILES = \
  auctionp2p.c \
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
  $(GESTION_PAIR_PERDU)/disparition-pair.c \
  $(GESTION_PAIR_PERDU)/disparition-superviseur.c \
  $(STRUCTURES_DIR)/structures-affichage.c \
  $(STRUCTURES_DIR)/structures-fonction.c \
  $(STRUCTURES_DIR)/structures-message.c \
  $(CONSENSUS_DIR)/supervise.c \
  $(CONSENSUS_DIR)/superviseur.c

# Génération des objets dans le dossier build
OBJ_FILES = $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRC_FILES))

# Règle par défaut
all: $(EXEC)

# Lien final
$(EXEC): $(OBJ_FILES)
	$(CC) $(CFLAGS) -o $@ $^

# Compilation des .o
$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Nettoyage
clean:
	rm -rf $(BUILD_DIR) $(EXEC)

# Recompilation complète
re: clean all

.PHONY: all clean re
