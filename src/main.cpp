#include "server/Server.hpp"

#include <cstring>
#include <iostream>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char **argv) {
  (void)argv;
  if (argc > 2) {
    std::cerr << "Usage: ./webserv [configuration file]" << std::endl;
    return 1;
  }
  Server server;
  if (!server.addListener("127.0.0.1", 8080)) // opens port 8080
    return 1;

  server.run(); // infinite loop (never returns until error/ ctrl+c)
  return 0;
}