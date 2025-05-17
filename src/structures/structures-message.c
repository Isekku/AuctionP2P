#include <stdint.h>
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../include/structures/structures-message.h"

/* Structure concernant l'ajout d'élément dans les listes chaînés */

char *strdup(const char *s) {
    if (s == NULL) return NULL;
    size_t len = strlen(s);
    char *copy = malloc(len + 1);
    if (copy != NULL) {
        memcpy(copy, s, len + 1);  // copie y compris le '\0'
    }
    return copy;
}

int add_suivant_liste_pairs(struct liste_pairs **pairs, uint16_t id, char *sig){
    if(*pairs == NULL){
        *pairs = malloc(sizeof(struct liste_pairs));
        if(*pairs == NULL){
            perror("Erreur lors de l'allocation de la structure liste_pairs");
            return -1;
        }
        memset(*pairs, 0, sizeof(struct liste_pairs));

        (*pairs)->pair = malloc(sizeof(struct consensus_pair));
        if((*pairs)->pair == NULL){
            perror("Erreur lors de l'allocation de la structure consensus_pair");
            free(*pairs);
            return -1;
        }
        memset((*pairs)->pair, 0, sizeof(struct consensus_pair));
        (*pairs)->pair->id = id;

        // Allouer et copier la chaîne sig
        if(sig != NULL){
            (*pairs)->pair->sig = strdup(sig);
            if((*pairs)->pair->sig == NULL){
                perror("Erreur lors de la duplication de sig");
                free_consensus_pair((*pairs)->pair);
                free(*pairs);
                *pairs = NULL;
                return -1;
            }
        } else {
            (*pairs)->pair->sig = NULL;
        }

        (*pairs)->suivant = NULL;
        return 0;
    }
    else return add_suivant_liste_pairs(&(*pairs)->suivant, id, sig);
}

int size_liste_pairs(struct liste_pairs *pairs){
    if(pairs == NULL) return 0;
    return 1 + size_liste_pairs(pairs->suivant);
}

int add_suivant_liste_infos(struct liste_infos **liste, struct info *nouvelle_info) {
    if (!nouvelle_info) return -1;

    struct info *copie = malloc(sizeof(struct info));
    if (!copie) return -1;

    copie->id = nouvelle_info->id;
    copie->port = nouvelle_info->port;
    copie->ip = nouvelle_info->ip;
    memcpy(copie->cle, nouvelle_info->cle, KEY_SIZE + 1); // Copie la clé (inclut le '\0')

    struct liste_infos *nouveau_noeud = malloc(sizeof(struct liste_infos));
    if (!nouveau_noeud) {
        free(copie);
        return -1;
    }

    nouveau_noeud->info = copie;
    nouveau_noeud->suivant = NULL;

    if (*liste == NULL) {
        *liste = nouveau_noeud;
    } else {
        struct liste_infos *temp = *liste;
        while (temp->suivant) temp = temp->suivant;
        temp->suivant = nouveau_noeud;
    }

    return 0;
}

int size_liste_infos(struct liste_infos *infos){
    if(infos == NULL) return 0;
    return 1 + size_liste_infos(infos->suivant);
}

int add_suivant_liste_ids(struct liste_ids **ids, uint16_t id){
    if(*ids == NULL){
        *ids = malloc(sizeof(struct liste_ids));
        if(*ids == NULL){
            perror("Erreur lors de l'allocation de la struct liste_ids");
            return -1;
        }
        memset(*ids, 0, sizeof(struct liste_ids));

        (*ids)->id = id;
        (*ids)->suivant = NULL;

        return 0;
    }
    else return add_suivant_liste_ids(&(*ids)->suivant, id);
}

int size_liste_ids(struct liste_ids *ids){
    if(ids == NULL) return 0;
    return 1 + size_liste_ids(ids->suivant);
}

/* Structures concernant les consensus (free)*/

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

/* Structures concernant l'adhésion dans les enchères (free)*/

void free_liste_infos(struct liste_infos *input){
    while (input != NULL) {
        struct liste_infos *next = input->suivant;
        free(input->info);
        free(input);
        input = next;
    }
}

void free_rejoindre_enchere(struct rejoindre_enchere *input){
    if(input != NULL){
        if(input->info != NULL) free(input->info);
        free_liste_infos(input->info_pairs);
        free(input);
    }
}

/* Structures concernant les enchères (free)*/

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

/* Structures représentant nos message (free)*/

void free_contenu_message(contenu_message *input, int code){
    if(code == 1 || code == 2){
        free_consensus(input->consensus);
    }

    else if((code >= 4 && code <= 7) || code == 51){
        free_rejoindre_enchere(input->rejoindre_enchere);
    }

    else if(code >= 8 && code <= 18){
        free_enchere(input->enchere);
    }
    free(input);
}

void free_message(struct message *input){
    if(input != NULL){
        free_contenu_message(input->message, input->code);
        free(input);
    }
}