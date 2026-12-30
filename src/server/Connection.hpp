#ifndef CONNECTION_HPP
#define CONNECTION_HPP

#include <ctime>
#include <string>

enum ConnectionState {
  CONNECTION_READING,
  CONNECTION_WRITING,
  CONNECTION_CLOSED,
  CONNECTION_CGI
};

class Connection {
private:
  int fd;
  int listenPort;
  std::string readBuffer;
  std::string writeBuffer;
  bool keepAlive;
  std::time_t lastActive;
  ConnectionState state;

  Connection(const Connection &other);
  Connection &operator=(const Connection &other);

public:
  Connection(int fd, int listenPort);
  ~Connection();

  int getFd() const;
  int getListenPort() const;
  std::string &getReadBuffer();
  std::string &getWriteBuffer();

  ConnectionState getState() const;
  std::time_t getLastActivity() const;
  bool isKeepAlive() const;

  void setState(ConnectionState newState);
  void setKeepAlive(bool value);
  void updateLastActive();
  void resetForNextResponse();
};

#endif