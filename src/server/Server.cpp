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

void Server::acceptClient(int listenFd) {
  int clientFd = accept(listenFd, NULL, NULL);
  if (clientFd == -1)
    return;
  if (fcntl(clientFd, F_SETFL, O_NONBLOCK) == -1) {
    std::perror("fcntl");
    close(clientFd);
    return;
  }
  struct pollfd pfd;
  pfd.fd = clientFd;
  pfd.events = POLLIN;
  pfd.revents = 0;
  pollFds.push_back(pfd);
}

void Server::removeClient(size_t index) {
  int fd = pollFds[index].fd;
  close(fd);
  writeBuffers.erase(fd);
  pollFds.erase(pollFds.begin() + index);
}

void Server::readClient(size_t index) {
  int fd = pollFds[index].fd;
  char buf[4096];
  ssize_t bytesRead = recv(fd, buf, sizeof(buf), 0);
  if (bytesRead <= 0) {
    removeClient(index);
    return;
  }
  writeBuffers[fd] =
      "HTTP/1.1 200 OK\r\n"
      "Content-Type: text/plain\r\n"
      "Content-Length: 5\r\n"
      "Connection: close\r\n"
      "\r\n"
      "Hello";
  pollFds[index].events = POLLOUT;
}

void Server::writeClient(size_t index) {
  int fd = pollFds[index].fd;
  std::string &data = writeBuffers[fd];
  ssize_t bytesSent = send(fd, data.c_str(), data.size(), 0);
  if (bytesSent <= 0) {
    removeClient(index);
    return;
  }
  data.erase(0, bytesSent);
  if (data.empty())
    removeClient(index);
}

void Server::run() {
  std::signal(SIGPIPE, SIG_IGN);
  while (true) {
    int ready = poll(&pollFds[0], pollFds.size(), 1000); // ready value is how many fds wake up
    if (ready < 0) {
      std::perror("poll");
      break;
    }
    if (ready == 0)
      continue;
    for (size_t i = 0; i < pollFds.size();) {
      size_t before = pollFds.size();
      short revents = pollFds[i].revents;
      if (revents & (POLLERR | POLLHUP | POLLNVAL)) {
        if (!isListener(pollFds[i].fd))
          removeClient(i);
      } else if (revents & POLLIN) {
        if (isListener(pollFds[i].fd))
          acceptClient(pollFds[i].fd);
        else
          readClient(i);
      } else if (revents & POLLOUT)
        writeClient(i);
      if (pollFds.size() >= before)
        ++i;
    }
  }
}