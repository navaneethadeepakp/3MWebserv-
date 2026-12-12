#include "Server.hpp"

Server::Server() {}

Server::~Server() {
  for (size_t i = 0; i < pollFds.size(); ++i) {
    if (!isListener(pollFds[i].fd))
      close(pollFds[i].fd);
  }
  for (size_t i = 0; i < listeners.size(); ++i)
    delete listeners[i];
}

bool Server::addListener(const std::string &host, int port) {
  Listener *listener = new Listener(host, port);
  if (!listener->init()) {
    delete listener;
    return false;
  }

  listeners.push_back(listener);

  struct pollfd pfd;
  pfd.fd = listener->getfd();
  pfd.events = POLLIN;
  pfd.revents = 0;
  pollFds.push_back(pfd);

  std::cout << "Listening on http://" << listener->getHost() << ":" << listener->getPort() << std::endl;
  return true;
}

bool Server::isListener(int fd) const {
  for (size_t i = 0; i < listeners.size(); ++i) {
    if (listeners[i]->getfd() == fd)
      return true;
  }
  return false;
}

void Server::run() {
  std::signal(SIGPIE, SIG_IGN);
  while (true) {
    int ready = poll(&pollFds[0], pollFds.size(), 1000);
    if (ready < 0) {
      std::perror("poll");
      break;
    }
    if (ready == 0)
      continue;
  }
}