#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define RELAY_IN_PORT 47002
#define HARNESS_OUT_PORT 47020
#define PAYLOAD_SIZE 160
#define PACKET_SIZE (4 + PAYLOAD_SIZE + PAYLOAD_SIZE)
#define BUFFER_MAX 10000

typedef struct {
    uint8_t data[PAYLOAD_SIZE];
    int valid;
} Frame;

Frame jitter_buffer[BUFFER_MAX];
int sock_out;
struct sockaddr_in addr_out;
long long t0 = 0;
long long delay_ms = 0;

long long get_current_time_ms() {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

void* playout_thread_func(void* arg) {
    int next_seq = 0;
    uint8_t out_buf[4 + PAYLOAD_SIZE];
    
    // Wait until initial playout window starts
    long long start_playout_t = t0 + delay_ms;
    while (get_current_time_ms() < start_playout_t) {
        usleep(1000);
    }

    while (1) {
        long long target_time = start_playout_t + (long long)next_seq * 20;
        long long now = get_current_time_ms();
        
        if (target_time > now) {
            usleep((target_time - now) * 1000);
        }

        uint32_t net_seq = htonl(next_seq);
        memcpy(out_buf, &net_seq, 4);

        if (next_seq < BUFFER_MAX && jitter_buffer[next_seq].valid) {
            memcpy(out_buf + 4, jitter_buffer[next_seq].data, PAYLOAD_SIZE);
        } else {
            memset(out_buf + 4, 0, PAYLOAD_SIZE); // Concealment / Blank frame
        }

        sendto(sock_out, out_buf, 4 + PAYLOAD_SIZE, 0, (struct sockaddr*)&addr_out, sizeof(addr_out));
        next_seq++;
    }
    return NULL;
}

int main() {
    int sock_in;
    struct sockaddr_in addr_in;
    uint8_t packet[PACKET_SIZE];

    char* t0_env = getenv("T0");
    char* delay_env = getenv("DELAY_MS");
    if (t0_env) t0 = atoll(t0_env);
    if (delay_env) delay_ms = atoll(delay_env);

    sock_in = socket(AF_INET, SOCK_DGRAM, 0);
    sock_out = socket(AF_INET, SOCK_DGRAM, 0);

    memset(&addr_in, 0, sizeof(addr_in));
    addr_in.sin_family = AF_INET;
    addr_in.sin_addr.s_addr = htonl(INADDR_ANY);
    addr_in.sin_port = htons(RELAY_IN_PORT);
    bind(sock_in, (struct sockaddr*)&addr_in, sizeof(addr_in));

    memset(&addr_out, 0, sizeof(addr_out));
    addr_out.sin_family = AF_INET;
    addr_out.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr_out.sin_port = htons(HARNESS_OUT_PORT);

    memset(jitter_buffer, 0, sizeof(jitter_buffer));

    pthread_t playout_thread;
    pthread_create(&playout_thread, NULL, playout_thread_func, NULL);

    while (1) {
        ssize_t len = recv(sock_in, packet, sizeof(packet), 0);
        if (len < 0) break;

        uint32_t net_seq;
        memcpy(&net_seq, packet, 4);
        uint32_t seq = ntohl(net_seq);

        if (seq < BUFFER_MAX) {
            // Recover current frame
            if (!jitter_buffer[seq].valid) {
                memcpy(jitter_buffer[seq].data, packet + 4, PAYLOAD_SIZE);
                jitter_buffer[seq].valid = 1;
            }
            // Recover previous frame via piggybacked FEC
            if (seq > 0 && !jitter_buffer[seq - 1].valid) {
                memcpy(jitter_buffer[seq - 1].data, packet + 4 + PAYLOAD_SIZE, PAYLOAD_SIZE);
                jitter_buffer[seq - 1].valid = 1;
            }
        }
    }

    close(sock_in);
    close(sock_out);
    return 0;
}