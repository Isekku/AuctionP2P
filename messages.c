#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <net/if.h>
#include "messages.h"

#define KEY_SIZE 113 

//FONCTION INTERNE
int simple_code(uint8_t *buffer, uint8_t code, size_t *length) {
    if(!(code==3 || code==50)) {
        return -1;
    }
    buffer[0] = code;
    *length = 1;
    return 0;
}

int code_id_ip_port(uint8_t *buffer, uint16_t id, uint8_t code, size_t *length, const struct sockaddr_in6 *addr) {
    if(!(code==4 || code==5 || code==7)) {
        return -1;
    }
    buffer[0] = code;
    
    uint16_t id_network = htons(id);
    memcpy(buffer + 1, &id_network, sizeof(uint16_t));
    memcpy(buffer + 3, &(addr->sin6_addr), sizeof(struct in6_addr));
    uint16_t port_network = addr->sin6_port;
    memcpy(buffer + 19, &port_network, sizeof(uint16_t));
    *length = 21;
    return 0;
}

// Le message de demande de liaison un octet avec code 3
uint8_t* create_join_request(size_t *length) {
    uint8_t *buffer = malloc(1);  // Alloue juste l'espace nécessaire
    if (buffer == NULL) {
        return NULL;
    }
    if (simple_code(buffer, 3, length) < 0) {
        free(buffer);
        return NULL;
    }
    return buffer;
}

// La reponse si l'id est disponible code 50
uint8_t* create_response_id(size_t *length) {
    uint8_t *buffer = malloc(1);  // Alloue juste l'espace nécessaire
    if (buffer == NULL) {
        return NULL;
    }
    if (simple_code(buffer, 50, length) < 0) {
        free(buffer);
        return NULL;
    }
    return buffer;
}

uint8_t* create_join_response(size_t *length, uint16_t id, const struct sockaddr_in6 *addr) {
    uint8_t *buffer = malloc(21); // code 1 + ID 2 + IP 16 + PORT 2
    if(buffer == NULL) {
        return NULL;
    }
    
    memset(buffer, 0, 21);
    
    if (code_id_ip_port(buffer, id, 4, length, addr) < 0) {
        free(buffer);
        return NULL;
    }
    
    return buffer;
}

uint8_t* create_info_message(size_t *length, uint8_t code, uint16_t id, const uint8_t *key, const struct sockaddr_in6 *addr) {
    if(!(code==5 || code==6)) {
        perror("Mauvais code pour message info (5 ou 6)");
        return NULL;
    }
    
    uint8_t *buffer = malloc(21 + KEY_SIZE); // 21 octets + taille de la clé
    if(buffer == NULL) {
        return NULL;
    }
    
    memset(buffer, 0, 21 + KEY_SIZE);
    
    if (code_id_ip_port(buffer, id, code, length, addr) < 0) {
        free(buffer);
        return NULL;
    }
    
    memcpy(buffer + 21, key, KEY_SIZE);
    *length = 21 + KEY_SIZE;
    
    return buffer;
}