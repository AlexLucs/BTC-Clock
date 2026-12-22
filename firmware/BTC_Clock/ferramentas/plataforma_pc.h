// Plataforma mínima para compilar tls_enxuto.cpp no PC (teste_tls.cpp): sockets POSIX no lugar do
// WiFiClient do ESP8266 e chamadas diretas no lugar das "thunks" (no PC a pilha é grande).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>

#define PSTR(s) (s)
#define strncpy_P strncpy
static inline uint32_t millis() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint32_t)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
static inline void optimistic_yield(uint32_t) {}
static inline uint32_t aleatorio() { return (uint32_t)random(); }
#define thunk_br_ssl_engine_recvapp_buf br_ssl_engine_recvapp_buf
#define thunk_br_ssl_engine_recvapp_ack br_ssl_engine_recvapp_ack
#define thunk_br_ssl_engine_recvrec_buf br_ssl_engine_recvrec_buf
#define thunk_br_ssl_engine_recvrec_ack br_ssl_engine_recvrec_ack
#define thunk_br_ssl_engine_sendapp_buf br_ssl_engine_sendapp_buf
#define thunk_br_ssl_engine_sendapp_ack br_ssl_engine_sendapp_ack
#define thunk_br_ssl_engine_sendrec_buf br_ssl_engine_sendrec_buf
#define thunk_br_ssl_engine_sendrec_ack br_ssl_engine_sendrec_ack

struct IPAddress {
  uint32_t v = 0;                       // ordem de rede
  IPAddress() {}
  IPAddress(uint8_t a, uint8_t b, uint8_t c, uint8_t d) { uint8_t x[4] = {a, b, c, d}; memcpy(&v, x, 4); }
};

// Semântica do WiFiClient do ESP8266: connected() = aberta ou com dados por ler; read() devolve 0 sem dados
class WiFiClient {
  int fd = -1;
 public:
  bool connect(const IPAddress& ip, uint16_t porta) {
    stop();
    fd = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(porta); a.sin_addr.s_addr = ip.v;
    if (::connect(fd, (sockaddr*)&a, sizeof a) < 0) { stop(); return false; }
    int um = 1; setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &um, sizeof um);
    fcntl(fd, F_SETFL, O_NONBLOCK);
    return true;
  }
  void setTimeout(unsigned long) {}
  int available() { if (fd < 0) return 0; int n = 0; ioctl(fd, FIONREAD, &n); return n; }
  bool aberta() {
    if (fd < 0) return false;
    char c; ssize_t r = recv(fd, &c, 1, MSG_PEEK | MSG_DONTWAIT);
    return r > 0 || (r < 0 && (errno == EAGAIN || errno == EWOULDBLOCK));
  }
  uint8_t connected() { return aberta() || available() > 0; }
  int read(uint8_t* b, size_t n) {
    if (fd < 0) return -1;
    ssize_t r = recv(fd, b, n, 0);
    if (r > 0) return (int)r;
    if (r < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) return 0;
    return 0;
  }
  size_t availableForWrite() { return fd < 0 ? 0 : 1460; }
  size_t write(const uint8_t* b, size_t n) {
    size_t f = 0;
    while (f < n) {
      ssize_t w = send(fd, b + f, n - f, MSG_NOSIGNAL);
      if (w > 0) f += (size_t)w;
      else if (w < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) usleep(200);
      else break;
    }
    return f;
  }
  void abort() { stop(); }              // no PC: fecha igual (no ESP8266 manda RST e não deixa TIME_WAIT)
  void stop() { if (fd >= 0) close(fd); fd = -1; }
};
