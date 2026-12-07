#ifndef LISTENER_HPP
#define LISTENER_HPP

#include <arpa/inet.h>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>


class Listener {
private:
  int fd;           // door's id from linux(starts at -1, meaning "no door yet")
  std::string host; // the building address (like "127.0.0.1")
  int port;         // he room number (like 8080)

  Listener(const Listener &other);
  Listener &operator=(const Listener &other); // Why are copy constructor & operator= in private:? Because you never want to accidentally clone a door — if two copies owned the same _fd, closing one would break the other!

public:
  Listener(const std::string &host, int port);
  ~Listener(); // When Listener is destroyed (~Listener()), it automatically shuts the door (close(_fd)) so we don't leak file descriptors

  bool init(); // which runs all the Phase 2 steps (socket, SO_REUSEADDR, O_NONBLOCK, bind, listen) and returns true if the door opened, or false if something faile
  int getfd() const;
  const std::string &getHost() const;
  int getPort() const;
};

#endif