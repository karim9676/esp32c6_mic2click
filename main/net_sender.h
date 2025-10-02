#pragma once
#include <stdint.h>
#include <stddef.h>

int net_connect(const char *ip_str, uint16_t port);
int net_send_all(int sock, const void *buf, size_t len);

