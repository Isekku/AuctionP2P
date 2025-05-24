#ifndef STRUCTURE_MESSAGES_H
#define STRUCTURE_MESSAGES_H

#include <netinet/in.h>

#define KEY_SIZE 113

/* Structures */

struct consensus_pair{
    uint16_t id;
    char *sig;
};

struct liste_pairs {
    struct consensus_pair *pair;
    struct liste_pairs *suivant;
};

struct consensus {
    struct consensus_pair *pair;
    char *mess;
    struct liste_pairs *liste_pairs;
};

struct info {
    uint16_t id;
    struct in6_addr ip;
    uint16_t port;
    char cle[KEY_SIZE+1];
};

struct liste_infos {
    struct info info;
    struct liste_infos *suivant;
};

struct rejoindre_enchere{
    struct info *info;
    struct liste_infos *info_pairs;
};

struct liste_ids {
    uint16_t id;
    struct liste_ids *suivant;
};

struct enchere{
    uint16_t id;
    uint32_t numero;
    uint32_t prix;
    struct liste_ids *id_pairs;
};

struct prix_dominant {
    uint16_t id;
    uint32_t prix;
    struct prix_dominant *suivant;
};

struct liste_encheres{
    uint32_t numero;
    struct prix_dominant *liste_prix;
    struct liste_encheres *suivant;
};

typedef union {
    struct consensus *consensus;
    struct rejoindre_enchere *rejoindre_enchere;
    struct enchere *enchere;
} contenu_message;

struct message{
    uint8_t code;
    contenu_message *message;
};

/* Fonction permettant de free */

void free_consensus_pair(struct consensus_pair *input);
void free_liste_pair(struct liste_pairs *input);
void free_consensus(struct consensus *input);

void free_liste_infos(struct liste_infos *input);
void free_rejoindre_enchere(struct rejoindre_enchere *input);

void free_liste_ids(struct liste_ids *input);
void free_enchere(struct enchere *input);

void free_contenu_message(contenu_message *input, int code);
void free_message(struct message *input);

void free_liste_prix(struct prix_dominant *liste);
void free_liste_encheres(struct liste_encheres *liste);

/* Autres */
int add_suivant_liste_pairs(struct liste_pairs **pairs, uint16_t id, char *sig);
int add_suivant_liste_infos(struct liste_infos **infos, struct info *info);
int add_suivant_liste_ids(struct liste_ids **ids, uint16_t id);
int add_suivant_liste_encheres(struct liste_encheres **encheres, uint32_t numero, uint32_t prix, uint16_t id);
int add_suivant_prix_dominant(struct prix_dominant **liste_prix, uint16_t id, uint32_t prix);

int size_liste_pairs(struct liste_pairs *pairs);
int size_liste_infos(struct liste_infos *infos);
int size_liste_ids(struct liste_ids *ids);
int size_pair(struct consensus_pair pair);
struct consensus_pair *get_pair_at_index(struct liste_pairs *pairs,int index);
int in_liste_pairs(uint16_t id ,struct liste_pairs *pairs);

int remove_suivant_liste_infos(struct liste_infos **infos, uint16_t id);
int remove_suivant_liste_encheres(struct liste_encheres **encheres, uint32_t numv);
int retirer_prix_dans_enchere(struct liste_encheres *encheres_actifs, uint16_t id);
void retirer_prix_dominant_par_id(struct prix_dominant **liste_prix, uint16_t id);

int change_prix_liste_encheres(struct liste_encheres **encheres_actif, uint32_t numv, uint32_t prix, uint16_t id);
struct prix_dominant *retourne_liste_prix_liste_enchere(struct liste_encheres *encheres_actifs, uint32_t numv);

#endif