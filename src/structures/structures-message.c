#include <stdint.h>
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../include/structures/structures-message.h"

/* Structure concernant l'ajout d'élément dans les listes chaînés */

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
            *pairs = NULL;
            return -1;
        }
        memset((*pairs)->pair, 0, sizeof(struct consensus_pair));
        (*pairs)->pair->id = id;
        
        // Allouer et copier la signature
        (*pairs)->pair->sig = malloc(strlen(sig) + 1);
        if((*pairs)->pair->sig == NULL) {
            perror("Erreur allocation signature");
            free((*pairs)->pair);
            free(*pairs);
            *pairs = NULL;
            return -1;
        }
        strcpy((*pairs)->pair->sig, sig);

        (*pairs)->suivant = NULL;
        return 0;
    }
    else return add_suivant_liste_pairs(&(*pairs)->suivant, id, sig);
}

int in_liste_pairs(uint16_t id ,struct liste_pairs *pairs){
    if(pairs->pair==NULL){
        return 0;
    }
    else if(id==pairs->pair->id){
        return 1;
    }
    else{
        return in_liste_pairs(id,pairs->suivant);
        
    }
    
}

int size_liste_pairs(struct liste_pairs *pairs){
    if(pairs == NULL) return 0;
    return 1 + size_liste_pairs(pairs->suivant);
}

int info_exists(struct liste_infos *infos, struct info *nouvelle_info) {
    while (infos != NULL) {
        if (infos->info.id == nouvelle_info->id) {  // ou une autre comparaison pertinente
            return 1;  // existe déjà
        }
        infos = infos->suivant;
    }
    return 0;  // pas trouvé
}

int add_suivant_liste_infos(struct liste_infos **infos, struct info *nouvelle_info) {
    if (infos == NULL) {
        fprintf(stderr, "ERREUR: pointeur vers liste_infos est NULL !\n");
        return -1;
    }

    if (*infos == NULL) {
        *infos = malloc(sizeof(struct liste_infos));
        if (*infos == NULL) {
            perror("Erreur allocation liste_infos");
            return -1;
        }
        (*infos)->info = *nouvelle_info;  // copie directe
        (*infos)->suivant = NULL;
        return 0;
    } else {
        if (info_exists(*infos, nouvelle_info)) {
            // L'info est déjà dans la liste, on n'ajoute pas
            return 0;
        }
        // Avancer vers le suivant jusqu'à NULL
        return add_suivant_liste_infos(&(*infos)->suivant, nouvelle_info);
    }
}


int size_liste_infos(struct liste_infos *infos){
    if(infos == NULL) return 0;
    return 1 + size_liste_infos(infos->suivant);
}

int remove_suivant_liste_infos(struct liste_infos **infos, uint16_t id) {
    if (*infos == NULL) return 0;

    if ((*infos)->info.id == id) {
        struct liste_infos *temp = *infos;
        *infos = (*infos)->suivant;

        free(temp);
        return 1;
    }

    return remove_suivant_liste_infos(&(*infos)->suivant, id);
}

int remove_suivant_liste_encheres(struct liste_encheres **encheres, uint32_t numv){
    if (*encheres == NULL) return 0;

    if ((*encheres)->numero == numv) {
        struct liste_encheres *temp = *encheres;
        *encheres = (*encheres)->suivant;

        free(temp);
        return 1;
    }

    return remove_suivant_liste_encheres(&(*encheres)->suivant, numv);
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

int add_suivant_prix_dominant(struct prix_dominant **liste_prix, uint16_t id, uint32_t prix) {
    struct prix_dominant *current = *liste_prix;
    while (current != NULL) {
        if (current->id == id && current->prix == prix) {
            return 0;
        }
        current = current->suivant;
    }

    struct prix_dominant *nouveau = malloc(sizeof(struct prix_dominant));
    if (nouveau == NULL) {
        perror("Erreur d'allocation mémoire pour prix_dominant");
        return -1;
    }

    nouveau->id = id;
    nouveau->prix = prix;
    nouveau->suivant = NULL;

    if (*liste_prix == NULL || (*liste_prix)->prix < prix) {
        nouveau->suivant = *liste_prix;
        *liste_prix = nouveau;
        return 0;
    }

    current = *liste_prix;
    while (current->suivant != NULL && current->suivant->prix >= prix) {
        current = current->suivant;
    }

    nouveau->suivant = current->suivant;
    current->suivant = nouveau;

    return 0;
}


void retirer_prix_dominant_par_id(struct prix_dominant **liste_prix, uint16_t id) {
    struct prix_dominant *courant = *liste_prix;
    struct prix_dominant *precedent = NULL;

    while (courant != NULL) {
        if (courant->id == id) {
            struct prix_dominant *tmp = courant;
            if (precedent == NULL) {
                *liste_prix = courant->suivant;
            } else {
                precedent->suivant = courant->suivant;
            }
            courant = courant->suivant;
            free(tmp);
        } else {
            precedent = courant;
            courant = courant->suivant;
        }
    }
}


int add_suivant_liste_encheres(struct liste_encheres **encheres, uint32_t numero, uint32_t prix, uint16_t id) {
    if (*encheres == NULL) {
        *encheres = malloc(sizeof(struct liste_encheres));
        if (*encheres == NULL) {
            perror("Erreur lors de l'allocation de struct liste_encheres");
            return -1;
        }
        memset(*encheres, 0, sizeof(struct liste_encheres));
        (*encheres)->numero = numero;
        (*encheres)->suivant = NULL;

        (*encheres)->liste_prix = malloc(sizeof(struct prix_dominant));
        if ((*encheres)->liste_prix == NULL) {
            perror("Erreur lors de l'allocation de struct prix_dominant");
            free(*encheres);
            *encheres = NULL;
            return -1;
        }
        (*encheres)->liste_prix->id = id;
        (*encheres)->liste_prix->prix = prix;
        (*encheres)->liste_prix->suivant = NULL;

        return 0;
    }

    // Si le numéro est déjà présent, on ajoute le prix dans la liste_prix
    if ((*encheres)->numero == numero) {
        // Ajout en tête dans liste_prix
        struct prix_dominant *nouveau = malloc(sizeof(struct prix_dominant));
        if (nouveau == NULL) {
            perror("Erreur lors de l'allocation struct prix_dominant");
            return -1;
        }
        nouveau->id = id;
        nouveau->prix = prix;
        nouveau->suivant = (*encheres)->liste_prix;
        (*encheres)->liste_prix = nouveau;
        return 0;
    }

    return add_suivant_liste_encheres(&(*encheres)->suivant, numero, prix, id);
}


int retirer_prix_dans_enchere(struct liste_encheres *encheres_actifs, uint16_t id) {
    struct liste_encheres *courant = encheres_actifs;

    while (courant != NULL) {
        retirer_prix_dominant_par_id(&courant->liste_prix, id);
        courant = courant->suivant;
    }

    return 0; 
}

int change_prix_liste_encheres(struct liste_encheres **encheres_actif, uint32_t numv, uint32_t prix, uint16_t id) {
    if (*encheres_actif == NULL) return 0;

    if ((*encheres_actif)->numero == numv) {
        return add_suivant_prix_dominant(&(*encheres_actif)->liste_prix, id, prix);
    }

    return change_prix_liste_encheres(&(*encheres_actif)->suivant, numv, prix, id);
}


struct prix_dominant *retourne_liste_prix_liste_enchere(struct liste_encheres *encheres_actifs, uint32_t numv) {
    puts("previens à l'avance aussi");
    if (encheres_actifs == NULL) {
        puts("Erreur: encheres_actifs est NULL au début !");
        return NULL;
    }
    while (encheres_actifs != NULL) {
        printf("Adresse du noeud actuel: %p\n", (void*)encheres_actifs);
        printf("numero = %u\n", encheres_actifs->numero);
        if (encheres_actifs->numero == numv) {
            if (encheres_actifs->liste_prix == NULL) {
                puts("Attention: liste_prix est NULL !");
            }
            return encheres_actifs->liste_prix;
        }
        encheres_actifs = encheres_actifs->suivant;
    }
    return NULL;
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
        // Libérer le pair principal
        if(input->pair != NULL) {
            free_consensus_pair(input->pair);
        }
        
        // Libérer le message
        if(input->mess != NULL) {
            free(input->mess);
        }
        
        // Libérer la liste des pairs
        if(input->liste_pairs != NULL) {
            free_liste_pair(input->liste_pairs);
        }
        
        // Libérer la structure elle-même
        free(input);
    }
}

/* Structures concernant l'adhésion dans les enchères (free)*/

void free_liste_infos(struct liste_infos *input){
    struct liste_infos *tmp;
    while(input != NULL){
        tmp = input;
        input = input->suivant;
        free(tmp);
    }
}


void free_rejoindre_enchere(struct rejoindre_enchere *input){
    if(input != NULL){
        if(input->info != NULL) {
            free(input->info);
        }
        if(input->info_pairs != NULL) {
            free_liste_infos(input->info_pairs);
        }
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
    if (input == NULL) return;

    if((code == 1 || code == 2) && input->consensus != NULL){
        free_consensus(input->consensus);
    }
    else if(((code >= 4 && code <= 7) || code == 51) && input->rejoindre_enchere != NULL){
        free_rejoindre_enchere(input->rejoindre_enchere);
    }
    else if((code >= 8 && code <= 18) && input->enchere != NULL){
        free_enchere(input->enchere);
    }

    // Toujours free input, sauf si c'est NULL (déjà géré plus haut)
    free(input);
}

void free_liste_prix(struct prix_dominant *liste) {
    struct prix_dominant *tmp;
    while (liste != NULL) {
        tmp = liste;
        liste = liste->suivant;
        free(tmp);
    }
}

void free_liste_encheres(struct liste_encheres *liste) {
    struct liste_encheres *tmp;
    while (liste != NULL) {
        tmp = liste;
        liste = liste->suivant;
        free_liste_prix(tmp->liste_prix);
        free(tmp);
    }
}

void free_message(struct message *input){
    if(input != NULL){
        if(input->message != NULL) free_contenu_message(input->message, input->code);
        free(input);
    }
}

int size_pair(struct consensus_pair pair){
    return 3 + strlen(pair.sig);
}

struct consensus_pair *get_pair_at_index(struct liste_pairs *pairs,int index){
    if(pairs==NULL || pairs->pair == NULL){
        return NULL;
    }
    else if(index<=0){
        return pairs->pair;
    }
    else{
        return get_pair_at_index(pairs->suivant,index-1);
    }
}