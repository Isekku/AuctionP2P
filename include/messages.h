#ifndef MESSAGES_H
#define MESSAGES_H

#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <stdlib.h>

#include "structures/structures-message.h"

#define KEY_SIZE 113

// Le message de demande de liaison un octet avec code 3
uint8_t* create_join_request(size_t *length);

// La reponse si l'id est disponible code 50
uint8_t* create_response_id(size_t *length);

// Création de réponse avec un nouvel ID (code 51)
uint8_t* create_response_newid(size_t *length, uint16_t id);

// Réponse à une demande de liaison (code 4)
uint8_t* create_join_response(size_t *length, uint16_t id, const struct sockaddr_in6 *addr);

// Messages d'information (codes 5 et 6)
uint8_t* create_info_message(size_t *length, uint8_t code, uint16_t id, const uint8_t *key, const struct sockaddr_in6 *addr);

// Message avec nombre (code 7)
uint8_t* create_nb_message(size_t *length, uint16_t id, uint16_t nb, struct sockaddr_in6 *addr, struct liste_infos *infos);

// Messages de vente (codes 8, 9, 11, 12, 14, 15)
uint8_t* create_selling_message(size_t *length, uint16_t code, uint16_t id, uint32_t numv, uint32_t prix);

// Message de déconnexion (code 13)
uint8_t* create_quit(size_t *length, uint16_t id);

// Message d'annulation de vente et de disparition du superviseur (codes 16, 17)
uint8_t* create_supervisor_disappearance(size_t *length, uint16_t id, uint32_t numv, uint8_t code);

// Message pour retirer des pairs disparus (code 18)
uint8_t* create_peers_disappearance(size_t *length, uint16_t id, uint16_t nb);

// Message code 1 envoyé par un pair P au superviseur Q (processus de consensus)
uint8_t* create_consensus_peer_message(size_t *length, uint16_t id, const uint8_t *mess, uint8_t lmess);

// Message code 2 envoyé par le superviseur Q aux pairs (processus de consensus)
uint8_t* create_consensus_supervisor_message(size_t *length, uint16_t id, const uint8_t *mess, uint8_t lmess, uint16_t nb, char *sig, struct liste_pairs *pairs);

//Message de code 20 envoyé par le superviseur Q aux pairs (processus de consensus)
uint8_t * create_large_consensus_supervisor_message(size_t *length, uint16_t id, uint16_t nb, struct liste_pairs *pairs);

#endif 