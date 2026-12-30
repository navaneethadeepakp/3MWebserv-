#ifndef SERVER_HPP
#define SERVER_HPP

#include "Connection.hpp"
#include "Listener.hpp"
#include "cgi/CgiProcess.hpp"

#include <csignal>
#include <map>
#include <poll.h>
#include <vector>

class Server {
private:
  std::vector<Listener *> listeners;       // pointers to heap Listener objects (one per port).
  std::vector<struct pollfd> pollFds;      // single array of all fds watched by poll() (both listeners and clients).
  std::map<int, Connection *> connections; // maps each clientFd → its heap Connection object.
  std::map<int, CgiProcess *> cgiPipes;

  Server(const Server &other);
  Server &operator=(const Server &other);

  bool isListener(int fd) const; // is the fd a front door or a client table
  int getListenPort(int listenFd) const;
  void acceptClient(int listenFd); // when someone knocked on a front door it call the accept and add it to the pollFds
  void readClient(size_t index);   // client sent bytes(POLLIN) - call recv() and prepare the reply
  void writeClient(size_t index);  // client ready to recive(POLLOUT) - call send()
  void removeClient(size_t index); // clientfinished or hunguo -> close(fd) and erase them from pollFds
  void checkTimeouts();

  bool isCgiFd(int fd) const;
  void startCgi(size_t clientIndex, const std::string &interpreter, const std::string &scriptPath,
                const std::string &body, const std::map<std::string, std::string> &envpMap);
  void handleCgiRead(size_t index);
  void handleCgiWrite(size_t index);
  void finishCgi(CgiProcess *cgi, bool timeout);
  void removePollFd(int fd);

  static const int CLIENT_TIMEOUT = 10;
  static const int CGI_TIMEOUT = 5;

public:
  Server();
  ~Server();

  bool addListener(const std::string &host, int port);
  void run();
};

#endif