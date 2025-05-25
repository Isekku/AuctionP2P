#ifndef SUPERVISE_CONSENSUS_H
#define SUPERVISE_CONSENSUS_H

#include <stdint.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "../structures/structures-message.h"

/**
 * Cette fonction permet à un pair d'envoyer son message de consensus
 * au superviseur. Elle crée le message approprié (Code 1) et l'envoie via UDP.
 * 
 * @param id Identifiant du pair
 * @param socketUdp Socket UDP pour la communication
 * @param socketEnchere Socket Enchere pour la communication
 * @param addr_superviseur Adresse du superviseur destinataire
 * @param messagerecv Message reçu à inclure dans le consensus
 * 
 * @return 0 en cas de succès, -1 en cas d'erreur d'envoi
 */
int supervise_consensus(uint16_t id, 
                       int socketUdp, 
                       int socketEnchere,
                       struct sockaddr_in6 *addr_superviseur,
                       uint8_t *messagerecv,
                       size_t length_messagerecv,
                       struct liste_infos *infos
                       );
#endif 