#ifndef HTONL_API_H
#define HTONL_API_H
#include <stdint.h>
uint32_t my_htonl(uint32_t host);
uint32_t my_ntohl(uint32_t net);
uint16_t my_htons(uint16_t host);
uint16_t my_ntohs(uint16_t net);
#endif
