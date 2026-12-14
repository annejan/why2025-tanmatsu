// lwIP has no reverse DNS: enet_address_get_host() then gives the address as text.
#pragma once
#include <stddef.h>
#include <netdb.h>
static inline struct hostent *gethostbyaddr(const void *addr, socklen_t len, int type) { return NULL; }
