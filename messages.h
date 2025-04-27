#ifndef MESSAGE_FORMAT_H
#define MESSAGE_FORMAT_H

#include <sys/socket.h>
#include <stdint.h>
#include <stdlib.h>

// Crée un message de demande de liaison (code 3)
uint8_t* create_join_request(size_t *length);

// Crée un message de réponse à une demande de liaison (code 4)
uint8_t* create_join_response(size_t *length, uint16_t id, const struct sockaddr_in6 *addr);

#endif