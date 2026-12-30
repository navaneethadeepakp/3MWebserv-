#include "Server.hpp"
#include "Connection.hpp"

Server::Server() {}

Server::~Server() {
  while (!cgiPipes.empty()) {
    CgiProcess *cgi = cgiPipes.begin()->second;
    if (cgi->getInFd() != -1)
      cgiPipes.erase(cgi->getInFd());
    if (cgi->getOutFd() != -1)
      cgiPipes.erase(cgi->getOutFd());
    delete cgi;
  }
  for (std::map<int, Connection *>::iterator it = connections.begin(); it != connections.end(); ++it) {
    close(it->first);
    delete it->second;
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

int Server::getListenPort(int listenFd) const {
  for (size_t i = 0; i < listeners.size(); ++i) {
    if (listeners[i]->getfd() == listenFd)
      return listeners[i]->getPort();
  }
  return 0;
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
  connections[clientFd] = new Connection(clientFd, getListenPort(listenFd));
  struct pollfd pfd;
  pfd.fd = clientFd;
  pfd.events = POLLIN;
  pfd.revents = 0;
  pollFds.push_back(pfd);
}

void Server::removeClient(size_t index) {
  int fd = pollFds[index].fd;

  for (std::map<int, CgiProcess *>::iterator it = cgiPipes.begin(); it != cgiPipes.end(); ++it) {
    if (it->second->getClientFd() == fd) {
      CgiProcess *cgi = it->second;
      if (cgi->getInFd() != -1) {
        int inFd = cgi->getInFd();
        cgiPipes.erase(inFd);
        removePollFd(inFd);
      }
      if (cgi->getOutFd() != -1) {
        int OutFd = cgi->getOutFd();
        cgiPipes.erase(OutFd);
        removePollFd(OutFd);
      }
      delete cgi;
      break;
    }
  }
  close(fd);
  std::map<int, Connection *>::iterator it = connections.find(fd);
  if (it != connections.end()) {
    delete it->second;
    connections.erase(fd);
  }
  removePollFd(fd);
}

void Server::readClient(size_t index) {
  int fd = pollFds[index].fd;
  Connection *connection = connections[fd];
  char buf[4096];
  ssize_t bytesRead = recv(fd, buf, sizeof(buf), 0);
  if (bytesRead <= 0) {
    removeClient(index);
    return;
  }
  connection->updateLastActive(); // If a client is actively reading or writing → updateLastActive() resets its clock, so it stays connected.
                                  // If a client sits completely silent for 30 seconds → updateLastActive() wasn't called, so the server detects the timeout and closes it!
  connection->getReadBuffer().append(buf, bytesRead);

  if (connection->getReadBuffer().find("\r\n\r\n") == std::string::npos)
    return;

  if (connection->getReadBuffer().find("Connection: close") != std::string::npos)
    connection->setKeepAlive(false);

  if (connection->getReadBuffer().find("GET /") == 0) {
    size_t space = connection->getReadBuffer().find(' ', 4);
    if (space != std::string::npos) {
      std::string path = connection->getReadBuffer().substr(4, space - 4);
      if (path.size() > 3 && path.substr(path.size() - 3) == ".py") {
        std::map<std::string, std::string> envMap;
        envMap["REQUEST_METHOD"] = "GET";
        envMap["QUERY_STRING"] = "";
        envMap["SERVER_PROTOCOL"] = "HTTP/1.1";
        envMap["GATEWAY_INTERFACE"] = "CGI/1.1";
        startCgi(index, "/usr/bin/python3", "./www" + path, "", envMap);
        return;
      }
    }
  }

  connection->getWriteBuffer() =
      std::string("HTTP/1.1 200 OK\r\n"
                  "Content-Type: text/plain\r\n"
                  "Content-Length: 5\r\n"
                  "Connection: ") +
      (connection->isKeepAlive() ? "keep-alive" : "close") +
      "\r\n\r\nHello";
  connection->setState(CONNECTION_WRITING);
  pollFds[index].events = POLLOUT;
}

void Server::writeClient(size_t index) {
  int fd = pollFds[index].fd;
  Connection *connection = connections[fd];
  std::string &data = connection->getWriteBuffer();
  ssize_t bytesSent = send(fd, data.c_str(), data.size(), 0);
  if (bytesSent <= 0) {
    removeClient(index);
    return;
  }
  connection->updateLastActive();
  data.erase(0, bytesSent);
  if (data.empty()) {
    if (connection->isKeepAlive()) {
      connection->resetForNextResponse();
      pollFds[index].events = POLLIN;
    } else
      removeClient(index);
  }
}

void Server::checkTimeouts() {
  std::time_t now = std::time(NULL);

  for (std::map<int, CgiProcess *>::iterator it = cgiPipes.begin(); it != cgiPipes.end();) {
    CgiProcess *cgi = it->second;
    if (now - cgi->getStartTime() >= CGI_TIMEOUT) {
      std::cout << "CGI timed out: pid=" << cgi->getPid() << std::endl;
      finishCgi(cgi, true);
      it = cgiPipes.begin();
      continue;
    }
    ++it;
  }
  for (size_t i = 0; i < pollFds.size();) {
    int fd = pollFds[i].fd;
    if (!isListener(fd) && !isCgiFd(fd)) {
      Connection *connection = connections[fd];
      if (connection->getState() != CONNECTION_CGI && now - connection->getLastActivity() >= CLIENT_TIMEOUT) {
        std::cout << "Client timed out: fd=" << fd << std::endl;
        removeClient(i);
        continue;
      }
    }
    ++i;
  }
}

void Server::run() {
  std::signal(SIGPIPE, SIG_IGN);
  while (true) {
    int ready = poll(&pollFds[0], pollFds.size(), 1000); // ready value is how many fds wake up
    if (ready < 0) {
      std::perror("poll");
      break;
    }
    checkTimeouts();
    if (ready == 0)
      continue;
    for (size_t i = 0; i < pollFds.size();) {
      int fd = pollFds[i].fd;
      size_t before = pollFds.size();
      short revents = pollFds[i].revents;
      if (isCgiFd(fd)) {
        if (revents & (POLLIN | POLLHUP | POLLNVAL))
          handleCgiRead(i);
        else if (revents & POLLOUT)
          handleCgiWrite(i);
      } else if (revents & (POLLERR | POLLHUP | POLLNVAL)) {
        if (!isListener(pollFds[i].fd))
          removeClient(i);
      } else if (revents & POLLIN) {
        if (isListener(pollFds[i].fd))
          acceptClient(pollFds[i].fd);
        else
          readClient(i);
      } else if (revents & POLLOUT)
        writeClient(i);
      if (pollFds.size() >= before) // only increment i if slot i was NOT erased (if removeClient(i) erased slot i, the next fd slid into index i, so keeping i unchanged prevents skipping it).
        ++i;
    }
  }
}