#ifndef STRUCTURES_FONCTIONS_H
#define STRUCTURES_FONCTIONS_H

#include <stdint.h>
#include "structures/structures-message.h"

struct message *reseau_to_structure(uint8_t *buffer);

int size_of_code_2_format(struct liste_pairs *pairs);

#endif