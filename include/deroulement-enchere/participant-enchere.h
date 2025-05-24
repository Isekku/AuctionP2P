#ifndef PARTICIPANT_ENCHERE_H
#define PARTICIPANT_ENCHERE_H

#include "../structures/structures-message.h"

int envoi_proposition(int sock_perso_udp, struct sockaddr_in6 addr_enchere, int id, int numv, int prix, struct liste_infos *infos);
int mise_en_place_enchere(struct liste_encheres **encheres_actif, struct enchere *reponse);
int mise_a_jour_enchere(struct liste_encheres **enchere_actifs, struct enchere *reponse);

#endif