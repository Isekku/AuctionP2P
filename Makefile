# Noms des exécutables
EXEC = auctionp2p
TEST_EXEC = test_cons

# Dossiers
SRC_DIR = src
STRUCTURES_DIR = $(SRC_DIR)/structures
REJOINDRE_ENCHERE_DIR = $(SRC_DIR)/rejoindre-enchere
SUPPRESSION_ENCHERE_DIR = $(SRC_DIR)/suppresion-enchere
DEROULEMENT_ENCHERE_DIR = $(SRC_DIR)/deroulement-enchere
FINALISATION_ENCHERE_DIR = $(SRC_DIR)/finalisation-enchere
CONSENSUS_DIR = $(SRC_DIR)/consensus
TEST_DIR = test

# Fichiers sources communs (sans les main)
COMMON_SRC = $(SRC_DIR)/gestion_code.c \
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
$(STRUCTURES_DIR)/structures-message.c \
$(CONSENSUS_DIR)/supervise.c \
$(CONSENSUS_DIR)/superviseur.c

# Fichiers sources pour auctionp2p
SRC_FILES = auctionp2p.c $(COMMON_SRC)

# Fichiers sources pour test_consensus
TEST_SRC_FILES = $(TEST_DIR)/test_consensus.c $(COMMON_SRC)

# Compilateur et options
CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -I./include

# Règle par défaut - compile les deux
all: $(EXEC) $(TEST_EXEC)

# Règle de compilation pour auctionp2p
$(EXEC): $(SRC_FILES)
	$(CC) $(CFLAGS) -o $(EXEC) $(SRC_FILES)

# Règle de compilation pour test_consensus
$(TEST_EXEC): $(TEST_SRC_FILES)
	$(CC) $(CFLAGS) -o $(TEST_EXEC) $(TEST_SRC_FILES)

# Nettoyer les exécutables
clean:
	rm -f $(EXEC) $(TEST_EXEC)

# Recompilation complète
re: clean all

# Règles individuelles
auctionp2p: $(EXEC)
testcons: $(TEST_EXEC)

.PHONY: all clean re auctionp2p testcons