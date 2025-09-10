#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "esp_log.h"
#include "lwip/def.h"

#define DNS_PORT 53
#define DNS_MAX_PACKET_SIZE 512
static const char *TAG = "dns_hijack";

// DNS header structure
struct DNSHeader {
    uint16_t id;
    uint16_t flags;
    uint16_t qdcount;
    uint16_t ancount;
    uint16_t nscount;
    uint16_t arcount;
};

// Start a simple DNS server that always replies with the given IP
void dns_hijack_start(const char *ap_ip) {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        ESP_LOGE(TAG, "Failed to create DNS socket");
        return;
    }
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(DNS_PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        ESP_LOGE(TAG, "Failed to bind DNS socket");
        close(sock);
        return;
    }
    ESP_LOGI(TAG, "DNS hijack server started");
    while (1) {
        uint8_t buf[DNS_MAX_PACKET_SIZE];
        struct sockaddr_in client_addr;
        socklen_t addrlen = sizeof(client_addr);
        int len = recvfrom(sock, buf, sizeof(buf), 0, (struct sockaddr *)&client_addr, &addrlen);
        if (len < sizeof(struct DNSHeader)) continue;
        struct DNSHeader *hdr = (struct DNSHeader *)buf;
        // Only handle standard queries (flags 0x0100)
        if (ntohs(hdr->flags) != 0x0100 || ntohs(hdr->qdcount) == 0) continue;
        // Build response
        hdr->flags = htons(0x8180); // Standard response, no error
        hdr->ancount = hdr->qdcount;
        // Find end of question
        int i = 12;
        while (i < len && buf[i] != 0) i++;
        i += 5; // null + type(2) + class(2)
        // Add answer
        if (i + 16 > DNS_MAX_PACKET_SIZE) continue;
        memcpy(buf + i, buf + 12, i - 12 - 5); // Copy name
        buf[i++] = 0; // End of name
        buf[i++] = 0; buf[i++] = 1; // Type A
        buf[i++] = 0; buf[i++] = 1; // Class IN
        buf[i++] = 0; buf[i++] = 0; buf[i++] = 0; buf[i++] = 30; // TTL 30s
        buf[i++] = 0; buf[i++] = 4; // Data length
        inet_pton(AF_INET, ap_ip, buf + i); // IP address
        i += 4;
        sendto(sock, buf, i, 0, (struct sockaddr *)&client_addr, addrlen);
    }
}
