#include "net_sender.h"
#include "esp_log.h"
#include "lwip/sockets.h"
#include <string.h>

static const char *TAG = "net";

int net_connect(const char *ip_str, uint16_t port)
{
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) { ESP_LOGE(TAG, "socket"); return -1; }

    struct sockaddr_in dest = {0};
    dest.sin_family = AF_INET;
    dest.sin_port = htons(port);
    dest.sin_addr.s_addr = inet_addr(ip_str);

    if (connect(s, (struct sockaddr*)&dest, sizeof(dest)) != 0) {
        ESP_LOGE(TAG, "connect %s:%u failed", ip_str, (unsigned)port);
        close(s);
        return -2;
    }
    ESP_LOGI(TAG, "connected to %s:%u", ip_str, (unsigned)port);
    return s;
}

int net_send_all(int sock, const void *buf, size_t len)
{
    const uint8_t *p = (const uint8_t*)buf;
    size_t sent = 0;
    while (sent < len) {
        int n = send(sock, p + sent, len - sent, 0);
        if (n <= 0) return -1;
        sent += (size_t)n;
    }
    return (int)sent;
}

