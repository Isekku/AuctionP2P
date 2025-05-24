#ifndef SUPERVISEUR_WARNING_H
#define SUPERVISEUR_WARNING_H

#include "../structures/structures-message.h"

int envoi_warning(int sock_perso_udp, struct sockaddr_in6 addr_enchere, int id, int numv, struct liste_encheres *encheres_actifs,struct liste_infos *infos);
int envoi_fin_enchere(int sock_perso_udp, int id, struct sockaddr_in6 addr_enchere, int numv, struct liste_encheres **encheres_actifs, struct liste_infos *infos);

#endif