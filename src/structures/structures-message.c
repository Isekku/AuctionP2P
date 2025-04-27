#include <stdint.h>
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../include/structures/structures-message.h"

int add_suivant_liste_pair(struct liste_pairs *pairs, uint16_t id, char *sig){
    if(pairs == NULL){
        pairs = malloc(sizeof(struct liste_pairs *));
        if(pairs == NULL) return -1;

        pairs->pair = malloc(sizeof(struct consensus_pair));
        if(pairs->pair == NULL){
            free(pairs);
            return -1;
        }
        pairs->pair->id = id;
        pairs->pair->sig = sig;

        pairs->suivant = NULL;
        return 0;
    }
    else return add_suivant_liste_pair(pairs->suivant, id, sig);
}

int add_suivant_liste_info(struct liste_infos *infos, struct info *info){
    if(infos == NULL){
        infos = malloc(sizeof(struct liste_infos *));
        if(infos == NULL) return -1;

        infos->info = info;
        infos->suivant = NULL;

        return 0;
    }
    else return add_suivant_liste_info(infos->suivant, info);
}

/* Structures concernant les consensus */

void free_consensus_pair(struct consensus_pair *input){
    if(input != NULL){
        if(input->sig != NULL) free(input->sig);
        free(input);
    }
}

void free_liste_pair(struct liste_pairs *input){
    if(input != NULL){
        free_consensus_pair(input->pair);
        free_liste_pair(input->suivant);
        free(input);
    }
}

void free_consensus(struct consensus *input){
    if(input != NULL){
        free_consensus_pair(input->pair);
        if(input->mess != NULL) free(input->mess);
        free_liste_pair(input->liste_pairs);
        free(input);
    }
}

/* Structures concernant l'adhésion dans les enchères */

void free_liste_infos(struct liste_infos *input){
    if(input != NULL){
        if(input->info != NULL) free(input->info);
        free_liste_infos(input->suivant);
        free(input);
    }
}

void free_rejoindre_enchere(struct rejoindre_enchere *input){
    if(input != NULL){
        if(input->info != NULL) free(input->info);
        free_liste_infos(input->info_pairs);
        free(input);
    }
}

/* Structures concernant les enchères */

void free_liste_ids(struct liste_ids *input){
    if(input != NULL){
        free_liste_ids(input->suivant);
        free(input);
    }
}

void free_enchere(struct enchere *input){
    if(input != NULL){
        free_liste_ids(input->id_pairs);
        free(input);
    }
}

/* Structures représentant nos message */

void free_message(struct message *input){
    if(input != NULL){
        if(input->code == 1 || input->code == 2) free_consensus((struct consensus *)input->message);
        else if((input->code >= 3 && input->code <= 7) || input->code == 50 || input->code == 51) free_rejoindre_enchere((struct rejoindre_enchere *)input->message);
        else if(input->code >= 8 && input->code <= 18) free_enchere((struct enchere *) input->message);
        free(input);
    }
}