#include "server/Listener.hpp"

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
  Listener listener("127.0.0.1", 8080);
  if (!listener.init())
    return 1;

  std::cout << "Listening on http://127.0.0.1:8080 ..." << std::endl;

  struct pollfd listenPfd;
  listenPfd.fd = listener.getfd();
  listenPfd.events = POLLIN;
  listenPfd.revents = 0;
  if (poll(&listenPfd, 1, -1) <= 0)
    return 1;

  int clientFd = accept(listener.getfd(), NULL, NULL); // why accept(webserv's fd) bcz - which fd door to open
  if (clientFd == -1)
    return -1;

  struct pollfd clientPfd;
  clientPfd.fd = clientFd;
  clientPfd.events = POLLIN;
  clientPfd.revents = 0;
  if (poll(&clientPfd, 1, -1) > 0) {
    char buf[1024];
    ssize_t bytesRead = recv(clientFd, buf, sizeof(buf) - 1, 0); // dshjgfahgdsfkJHGSFDKHGasfdkHGSAF
    if (bytesRead > 0) {
      buf[bytesRead] = '\0';
      std::cout << "---------BROWSER SENT---------\n"
                << buf << std::endl;
    }
  }

  const char *response =
      "HTTP/1.1 200 OK\r\n"
      "Content-Type: text/plain\r\n"
      "Content-Length: 5\r\n"
      "\r\n"
      "Hello";
  send(clientFd, response, std::strlen(response), 0);

  close(clientFd);
  return 0;
}