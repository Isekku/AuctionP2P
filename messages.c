#include <sys/socket.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <net/if.h>

// Le message de demande de liaison un octet avec code 3
uint8_t* create_join_request(size_t *length) {
    uint8_t *buffer = malloc(1);  // Alloue juste l'espace nécessaire
    if (buffer == NULL) {
        return -1; 
    }
    buffer[0] = 3;    
    *length = 1;      
    return buffer;
}

uint8_t* create_join_response(size_t *length, uint16_t id, const struct sockaddr_in6 *addr) {
    
    uint8_t *buffer = malloc(21); // code 1 + ID 2 + IP 16 + PORT 2
    if(buffer == NULL){
        return -1;
    }

    memset(buffer,0,21);

    buffer[0] = 4; // CODE = 4 pour une réponse de liaison
    
    uint16_t id_network = htons(id);
    memcpy(buffer + 1, &id_network, sizeof(uint16_t));
    memcpy(buffer + 3, &(addr->sin6_addr), sizeof(struct in6_addr));
    uint16_t port_network = addr->sin6_port; 
    memcpy(buffer + 19, &port_network, sizeof(uint16_t));
    *length = 21;
    
    return buffer;

}