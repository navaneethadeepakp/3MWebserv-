#ifndef SERVER_HPP
#define SERVER_HPP

#include "Connection.hpp"
#include "Listener.hpp"

#include <csignal>
#include <map>
#include <poll.h>
#include <vector>

class Server {
private:
  std::vector<Listener *> listeners;       // lists of all the ports
  std::vector<struct pollfd> pollFds;      // holds all the ports(fd) and the chrome tabs connected
  std::map<int, Connection *> connections; // a notebook mapping each clientFd(fd 4 -> "HTTP/1.1 200 ok.. Hello")

  Server(const Server &other);
  Server &operator=(const Server &other);

  bool isListener(int fd) const; // is the fd a front door or a client table
  int getListenPort(int listenFd) const;
  void acceptClient(int listenFd); // when someone knocked on a front door it call the accept and add it to the pollFds
  void readClient(size_t index);   // client sent bytes(POLLIN) - call recv() and prepare the reply
  void writeClient(size_t index);  // client ready to recive(POLLOUT) - call send()
  void removeClient(size_t index); // clientfinished or hunguo -> close(fd) and erase them from pollFds

public:
  Server();
  ~Server();

  bool addListener(const std::string &host, int port);
  void run();
};

#endif