#include "Listener.hpp"

#include <arpa/inet.h>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

Listener::Listener(const std::string &host, int port) : fd(-1), host(host), port(port) {} // why im setting fd = -1 bcz it tells that i haven't opened any fd yet.

Listener::~Listener() {
  if (fd != -1)
    close(fd);
}

bool Listener::init() {
  fd = socket(AF_INET, SOCK_STREAM, 0); // creates a new door(create TCP IPV4 socket)
  if (fd == -1) {
    std::perror("socket");
    return false;
  }

  int opt = 1; // allow reusing the room right away after restart
  if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
    std::perror("setsockopt");
    close(fd);
    fd = -1;
    return false;
  }

  // Never freeze like a statue (non-blocking)
  if (fcntl(fd, F_SETFL, O_NONBLOCK) == -1) {
    std::perror("fcntl");
    close(fd);
    fd = -1;
    return false;
  }

  // Write the address sign (IPv4 + IP + port)
  struct sockaddr_in addr;
  std::memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  if (host.empty() || host == "0.0.0.0")
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
  else {
    addr.sin_addr.s_addr = inet_addr(host.c_str());
    if (addr.sin_addr.s_addr == INADDR_NONE) {
      std::cerr << "Error: invalid host address: " << host << std::endl;
      close(fd);
      fd = -1;
      return false;
    }
  }

  // Nail the door onto the room (bind)
  if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
    std::perror("bind");
    close(fd);
    fd = -1;
    return false;
  }

  // Flip sign to OPEN and make a waiting line (listen)
  if (listen(fd, SOMAXCONN) == -1) {
    std::perror("listen");
    close(fd);
    fd = -1;
    return false;
  }
  return true;
}

int Listener::getfd() const {
  return fd;
}

const std::string &Listener::getHost() const {
  return host;
}

int Listener::getPort() const {
  return port;
}
