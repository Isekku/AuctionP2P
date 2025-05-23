#include <stdint.h>
#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <netinet/in.h>

#include <arpa/inet.h>

#include "../../include/structures/structures-message.h"

/** Fonction permettant de convertir un uint8_t * en uint16_t. */
uint16_t convert_to_uint16(uint8_t *input) {
    assert(input != NULL);
    
    uint16_t result;
    memcpy(&result, input, sizeof(uint16_t));
    return ntohs(result);
}

/** Fonction permettant de convertir un uint8_t * en uint32_t. */
uint32_t convert_to_uint32(uint8_t *input) {
    assert(input != NULL);
    
    uint32_t result;
    memcpy(&result, input, sizeof(uint32_t));
    return ntohl(result);
}

/**
 * Fonction permettant de récupérer toutes les pairs qui sont sous la forme (id, lsig, sig)
 * 
 * @param nb Le nombre de pair à récupérer
 * @param buffer Pointeur vers où se trouve la première pair
 * @param liste_pairs Un pointeur vers où sera stocké les pairs
 */
int get_all_pairs(int nb, uint8_t *buffer, struct liste_pairs **liste_pairs){
    printf("NB:%u\n", nb);
    for(int i = 0; i < nb; i++){
        uint16_t id_pair = convert_to_uint16(buffer);
        printf("ID_PAIR n-%d: %u\n",i, id_pair);

        uint8_t lsig_pair = *(buffer + 2); // On fait un décalage de 2 de plus pour être juste après lsig du cas NB <= 3
        printf("LSIG_PAIR n-%d: %u\n",i, lsig_pair);
        char *sig_pair = malloc(lsig_pair + 1);
        if(sig_pair == NULL){
            perror("Erreur lors de l'allocation de la signature d'un pair");
            return -1;
        }


        memcpy(sig_pair, buffer + 3, lsig_pair);
        sig_pair[lsig_pair] = '\0';

        if(add_suivant_liste_pairs(liste_pairs, id_pair, sig_pair) == -1){
            free(sig_pair);
            perror("Erreur lors de l'ajout d'un élément dans la liste des pairs");
            return -1;
        };
        free(sig_pair); // AJOUT A CAUSE DU SEGMENTATION FAULT

        buffer += (2 + 1 + lsig_pair); // On fait un décalage de lsig_pair en plus pour être à la position du consesus_pair suivant
    }
    return 0;
}

/**
 * Fonction permettant de créer une structure consensus en fonction du code donné en paramètre.
 * @param code Un entier valant 1 ou 2.
 * @param buffer Le message initial avancé d'un octet (car le code est déjà en notre possession)
 */
struct consensus *make_struct_consensus(int code, uint8_t *buffer){
    struct consensus *res = NULL;
    char *mess = NULL;
    char *sig = NULL;
    struct consensus_pair *pair = NULL;
    struct liste_pairs *liste_pairs = NULL;

    printf("CODE: %u\n", code);
    if((res = malloc(sizeof(struct consensus))) == NULL){
        perror("Erreur lors de l'allocution de consensus");
        goto error;
    }
    uint16_t id = convert_to_uint16(buffer);
    printf("ID: %u\n", id);

    uint8_t lmess = *(buffer + 2); //On fait un décalage de 2 car les 2 premiers octets représente l'id
    printf("LMESS: %u\n", lmess);
    if((mess = malloc(lmess + 1)) == NULL){
        perror("Erreur lors de l'allocation du message");
        goto error;
    }
    memcpy(mess, buffer + 2 + 1, lmess); // On fait un décalage de 1 car l'octet d'avant représentait la taille
    mess[lmess] = '\0';
    printf("MESS: %s\n", mess);

    uint8_t lsig = *(buffer + 2 + 1 + lmess); // On fait un décalage de lmess pour être juste après le message
    printf("LSIG: %u\n", lsig);
    if((sig = malloc(lsig + 1)) == NULL){
        perror("Erreur lors de l'allocation de la signature");
        goto error;
    }
    memcpy(sig, buffer + 2 + 1 + lmess + 1, lsig); // On fait un décalage de 1 en plus pour être juste après lsig
    sig[lsig] = '\0';
    printf("SIG: %s\n", sig);

    if((pair = malloc(sizeof(struct consensus_pair))) == NULL){
        perror("Erreur lors de l'allocation du consensus_pair");
        goto error;
    }
    pair->id = id;
    pair->sig = sig;

    if(code == 2){
        uint16_t nb = convert_to_uint16(buffer + 2 + 1 + lmess + 1 + lsig); // On fait un décalage de lsig en plus pour être juste après la signature
        if(nb > 0){
            uint8_t *pairs_liste = buffer + 2 + 1 + lmess + 1 + lsig + 2; // On fait un décalage de 2 en plus pour être juste après NB
            if(get_all_pairs(nb, pairs_liste, &liste_pairs) == -1){
                goto error;
            };
        }
    }

    res->pair = pair;
    res->mess = mess;
    res->liste_pairs = liste_pairs;
    
    return res;

    error:
        if(res != NULL) free_consensus(res);
        if(mess != NULL) free(mess);
        if(sig != NULL) free(sig);
        if(pair != NULL) free_consensus_pair(pair);
        if(liste_pairs != NULL) free_liste_pair(liste_pairs);
        return NULL;
}

/**
 * Fonction permettant de récupérer toutes les infos des pairs qui sont sous la forme (id, ip, port)
 * 
 * @param nb Le nombre d'info à récupérer
 * @param buffer Pointeur vers où se trouve la première pair
 * @param liste_pairs Un pointeur vers où sera stocké les pairs
 */
int get_all_infos(int nb, uint8_t *buffer, struct liste_infos **liste_infos){
    for(int i = 0; i < nb; i++){
        struct info *info;

        uint16_t id = 0;
        struct in6_addr *ip;
        uint16_t port = 0;

        if((info = malloc(sizeof(struct info))) == NULL){
            perror("Erreur lors de l'allocation de la structure info");
            return -1;
        }
        if((ip = malloc(sizeof(struct in6_addr))) == NULL){
            perror("Erreur lors de l'allocation de la structure in6_addr");
            free(info);
            return -1;
        }

        id = convert_to_uint16(buffer);
        memcpy(ip, buffer+2, 16);
        port = convert_to_uint16(buffer + 2 + 16);
        memcpy(info->cle, buffer+2+16+2, KEY_SIZE);
        info->cle[KEY_SIZE] = '\0';

        info->id = id;
        info->ip = *ip;
        info->port = port;

        if(add_suivant_liste_infos(liste_infos, info) == -1){
            return -1;
        }
        buffer += (2+16+2+KEY_SIZE);
    }
    return 0;
}

/**
 * Fonction permettant de créer une structure rejoindre_enchere en fonction du code donné en paramètre.
 * @param code Un entier valant 4 et 7 ou 51.
 * @param buffer Le message initial avancé d'un octet (car le code est déjà en notre possession)
 */
struct rejoindre_enchere *make_struct_rejoindre_enchere(int code, uint8_t *buffer){
    struct rejoindre_enchere *res = NULL;
    struct info *info = NULL;
    struct liste_infos *liste_infos = NULL;

    uint16_t id = 0;
    struct in6_addr *ip = NULL;
    uint16_t port = 0;
    uint16_t nb = 0;

    if((res = malloc(sizeof (struct rejoindre_enchere))) == NULL){
        perror("Erreur lors de l'allocation de la structure rejoindre_enchere");
        goto error;
    }

    if((info = malloc(sizeof(struct info))) == NULL){
        perror("Erreur lors de l'allocation de la structure info");
        goto error;
    }

    if((ip = malloc(sizeof(struct in6_addr))) == NULL){
        perror("Erreur lors de l'allocation de la structure in6_addr");
        goto error;
    }

    id = convert_to_uint16(buffer);
    
    if(code != 51){
        memcpy(ip, buffer+2, 16); //On a fait +2 parce qu'on est après le ID et 16 parce que c'est la taille d'une adresse ip

        port = convert_to_uint16(buffer+2+16);  

        info->cle[0] = '\0';  
        if(code == 5 || code == 6){
            memcpy(info->cle, buffer+2+16+2, KEY_SIZE);
            info->cle[KEY_SIZE] = '\0';
        }

        else if(code == 7){
            nb = convert_to_uint16(buffer+2+16+2);
            uint8_t *info_pairs = buffer+2+16+2+2;
            if((get_all_infos(nb, info_pairs, &liste_infos)) == -1) goto error;
        }
    }

    info->id = id;
    memcpy(&info->ip, ip, sizeof(info->ip));
    info->port = port;

    res->info = info;
    res->info_pairs = liste_infos;

    return res;

    error:
        if(res != NULL) free_rejoindre_enchere(res);
        if(info != NULL) free(info);
        if(liste_infos != NULL) free_liste_infos(liste_infos);
        if(ip != NULL) free(ip);
        return NULL;
}

/**
 * Fonction permettant de récupérer toutes les pairs d'id qui sont sous la forme (id)
 * 
 * @param nb Le nombre de pair à récupérer
 * @param buffer Pointeur vers où se trouve la première pair
 * @param liste_pairs Un pointeur vers où sera stocké les pairs
 */
int get_all_ids(int nb, uint8_t *buffer, struct liste_ids **liste_ids){
    for(int i = 0; i < nb; i++){
        uint16_t id;

        id = convert_to_uint16(buffer);

        if(add_suivant_liste_ids(liste_ids, id) == -1) return -1;
        buffer += 2;
    }
    return 0;
}

/**
 * Fonction permettant de créer une structure enchere en fonction du code donné en paramètre.
 * @param code Un entier valant entre 8 ou 18.
 * @param buffer Le message initial avancé d'un octet (car le code est déjà en notre possession)
 */
struct enchere *make_struct_enchere(int code, uint8_t *buffer){

    
    struct enchere *res = NULL;
    struct liste_ids *pairs = NULL;
    uint16_t id = 0;
    uint32_t numv = 0;
    uint32_t prix = 0;
    
   
    res = malloc(sizeof(struct enchere));
    
    
    if(res == NULL){
        perror("Erreur lors de l'allocation de la structure enchère");
        goto error;
    }
    
   
    id = convert_to_uint16(buffer);

    
    if(code != 18 && code != 13){
       
        numv = convert_to_uint32(buffer+2);
        if(code != 16 && code != 17) prix = convert_to_uint32(buffer+2+4);
    }
    else if(code == 18){
      
        uint16_t nb = convert_to_uint16(buffer+2);

        res->numero = nb;  // Stocker NB dans numero
       
        // PAS d'appel à get_all_ids
    }

    res->id = id;
    if(code != 18) res->numero = numv;  // Déjà fait pour code 18
    res->prix = prix;
    res->id_pairs = pairs;

    return res;
    
error:

    if(res != NULL) free_enchere(res);
    if(pairs != NULL) free_liste_ids(pairs);
    return NULL;
}


/**
 * Fonction permettant de choisir le contenu_message et de le remplir en fonction du code donné en paramètre
 * 
 * @param code Le code du message
 * @return un struct consensus si le code vaut 1 ou 2, un struct rejoindre_enchere si le code est vaut 4, 5, 6, 7 ou un struct enchere si le code est entre 8 et 18.
 */
contenu_message *code_to_contenu_message(int code, uint8_t *buffer){
  
    
    assert(buffer != NULL);
    
    if(code == 3 || code == 50) {
        printf("Code 3 ou 50, return NULL\n");
        return NULL;
    }
    
   
    contenu_message *contenu = malloc(sizeof(contenu_message));
  
    
    if(contenu == NULL){
        perror("Erreur lors de l'allocation de contenu_message");
        return NULL;
    }
    
    if(code == 1 || code == 2) {
       
        contenu->consensus = make_struct_consensus(code, buffer);
    }
    else if((code >= 4 && code <= 7) || code == 51) {
      
        contenu->rejoindre_enchere = make_struct_rejoindre_enchere(code, buffer);
    }
    else if(code >= 8 && code <= 18) {
       
        contenu->enchere = make_struct_enchere(code, buffer);
       
    }
    
   
    return contenu;
}

/**
 * Fonction permettant de passer d'un message réseau à la structure message.
 * 
 * @param buffer Message en format réseaux
 * @return La structure message du message donné en argument sous forme réseau
 */
struct message *reseau_to_structure(uint8_t *buffer){
   
    assert(buffer != NULL);
    
    struct message *res;
    uint8_t code = buffer[0];
   
    
   
    contenu_message *contenu = code_to_contenu_message(code, buffer+1);
   
    
   
    res = malloc(sizeof(struct message));
    
    
    if(res == NULL){
        
        if(contenu != NULL) {
            free_contenu_message(contenu, code);
        }
        return NULL;
    }
    
  
    res->code = code;
    res->message = contenu;
    
    
    return res;
}

int size_of_code_2_format(struct liste_pairs *pairs){
    printf("size of code 2");
    int size = 0;
    struct liste_pairs * temp = pairs;

    while(temp!=NULL){
        size+=1;//Pour id 
        size+= strlen(temp->pair->sig);// la sig
        size+=1; //Pour LSIG
        temp = temp->suivant;
    }

    return size;

}