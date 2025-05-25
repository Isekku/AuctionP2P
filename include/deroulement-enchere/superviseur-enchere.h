#ifndef SUPERVISEUR_ENCHERE_H
#define SUPERVISEUR_ENCHERE_H

#include "../structures/structures-message.h"

int initier_vente(int sock_perso_udp, struct sockaddr_in6 addr_enchere, int id, int cpt, int prix, struct liste_encheres **encheres_actif, uint32_t *numVente, int *isSuperviseur, struct liste_infos *infos);
int verifier_validite_nouveau_prix(int sock_perso_udp, int id, struct sockaddr_in6 addr_enchere, struct liste_encheres **enchere_actifs, struct enchere *reponse, struct liste_infos *infos);

#endif