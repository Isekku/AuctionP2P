#ifndef CONSENSUS_SUPERVISEUR_H
#define CONSENSUS_SUPERVISEUR_H

#include <stdint.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "../structures/structures-fonctions.h"
#include "../structures/structures-message.h"

/**
 * Cette fonction initialise et gère le processus de consensus côté superviseur.
 * Elle attend les messages des pairs, puis envoie une réponse de consensus en multicast.
 * 
 * @param id Identifiant du superviseur
 * @param socketUdp Socket UDP pour la communication
 * @param addr_perso Adresse personnelle du superviseur pour écouter
 * @param sig Signature du superviseur
 * @param addr_liaison Adresse de liaison pour l'envoi multicast
 * @param firstmessage Le message multififusé par Q qui a lancé le consensus
 * 
 * @return 0 en cas de succès, valeur négative en cas d'erreur
 */
int consensus_superviseur(uint16_t id, 
                         int socketUdp, 
                         uint8_t *sig,
                         struct sockaddr_in6 *addr_liaison, 
                         uint8_t *firstmessage,
                         size_t length_firstmessage,
                         struct liste_infos *infos
                         );

#endif