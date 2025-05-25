#ifndef STRUCTURES_AFFICHAGE_H
#define STRUCTURES_AFFICHAGE_H

#include <stdint.h>
#include "messages.h"
#include "structures/structures-message.h"

/* Affiche une structure consensus_pair */
void afficher_consensus_pair(struct consensus_pair *pair);

/* Affiche une liste chaînée de structures liste_pairs */
void afficher_liste_pairs(struct liste_pairs *liste);

/* Affiche une structure consensus */
void afficher_consensus(struct consensus *cons);

/* Affiche une structure info */
void afficher_info(struct info inf);

/* Affiche une liste chaînée de structures liste_infos */
void afficher_liste_infos(struct liste_infos *liste);

/* Affiche une structure rejoindre_enchere */
void afficher_rejoindre_enchere(struct rejoindre_enchere *rejoindre);

/* Affiche une liste chaînée de structures liste_ids */
void afficher_liste_ids(struct liste_ids *liste);

/* Affiche une structure enchere */
void afficher_enchere(struct enchere *ench);

/* Affiche liste enchère */
void afficher_liste_enchere(struct liste_encheres *encheres);

/* Affiche une structure message */
void afficher_message(struct message *msg);

void afficher_liste_prix_dominant(struct prix_dominant *liste_prix);

void afficher_liste_enchere(struct liste_encheres *encheres);

void afficher_pretty_liste_infos(struct liste_infos *liste);

#endif