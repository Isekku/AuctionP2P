#ifndef PAIR_QUITTANT_H
#define PAIR_QUITTANT_H

#include "../structures/structures-message.h"

int envoi_desistement_enchere(int sock_perso_udp, struct sockaddr_in6 addr_enchere, int id, struct liste_infos *infos);

#endif