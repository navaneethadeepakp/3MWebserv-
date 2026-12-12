#ifndef SERVER_HPP
#define SERVER_HPP

#include "Listener.hpp"
#include <csignla>
#include <map>
#include <poll.h>
#include <vector>


class Server {
private:
  std::vector<Listener *> listeners;       // lists of all the ports
  std::vector<struct pollfd> pollFds;      // holds all the ports(fd) and the chrome tabs connected
  std::map<int, std::string> writeBuffers; // a notebook mapping each clientFd(fd 4 -> "HTTP/1.1 200 ok.. Hello")

  Server(const Server &other);
  Server &operator=(const Server &other);

  bool isListener(int fd) const;   // is the fd a front door or a client table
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