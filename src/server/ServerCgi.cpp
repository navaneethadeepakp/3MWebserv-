#include "Connection.hpp"
#include "Server.hpp"

#include <sys/wait.h>

bool Server::isCgiFd(int fd) const {
  return cgiPipes.find(fd) != cgiPipes.end();
}

void Server::removePollFd(int fd) {
  for (size_t i = 0; i < pollFds.size(); ++i) {
    if (pollFds[i].fd == fd) {
      pollFds.erase(pollFds.begin() + i);
      return;
    }
  }
}

void Server::startCgi(size_t clientIndex, const std::string &interpreter,
                      const std::string &scriptPath, const std::string &body,
                      const std::map<std::string, std::string> &envpMap) {
  int clientFd = pollFds[clientIndex].fd;
  Connection *connection = connections[clientFd];

  CgiProcess *cgi = new CgiProcess(clientFd, body);
  if (!cgi->start(interpreter, scriptPath, envpMap)) {
    delete cgi;
    connection->getWriteBuffer() =
        "HTTP/1.1 500 Internal Server Error\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: 21\r\n"
        "Connection: close\r\n\r\n"
        "Internal Server Error";
    connection->setKeepAlive(false);
    connection->setState(CONNECTION_WRITING);
    pollFds[clientIndex].events = POLLOUT;
    return;
  }

  connection->setState(CONNECTION_CGI);
  pollFds[clientIndex].events = 0; // Pause Chrome's fd while Python runs

  // Watch Python's stdout pipe (outFd) for POLLIN
  if (cgi->getOutFd() != -1) {
    struct pollfd pfd;
    pfd.fd = cgi->getOutFd();
    pfd.events = POLLIN;
    pfd.revents = 0;
    pollFds.push_back(pfd);
    cgiPipes[cgi->getOutFd()] = cgi;
  }

  // Watch Python's stdin pipe (inFd) for POLLOUT (only if body was not empty)
  if (cgi->getInFd() != -1) {
    struct pollfd pfd;
    pfd.fd = cgi->getInFd();
    pfd.events = POLLIN;
    pfd.revents = 0;
    pollFds.push_back(pfd);
    cgiPipes[cgi->getInFd()] = cgi;
  }
}

void Server::handleCgiWrite(size_t index) {
  int fd = pollFds[index].fd;
  CgiProcess *cgi = cgiPipes[fd];
  std::string &input = cgi->getInputData();

  if (!input.empty()) {
    ssize_t written = write(fd, input.c_str(), input.size());
    if (written <= 0) {
      cgiPipes.erase(fd);
      cgi->closeInFd();
      pollFds.erase(pollFds.begin() + index);
      return;
    }
    input.erase(0, written);
  }

  if (input.empty()) {
    cgiPipes.erase(fd);
    cgi->closeInFd();
    pollFds.erase(pollFds.begin() + index);
  }
}

void Server::handleCgiRead(size_t index) {
  int fd = pollFds[index].fd;
  CgiProcess *cgi = cgiPipes[fd];
  char buf[4096];
  ssize_t bytesRead = read(fd, buf, sizeof(buf));
  if (bytesRead > 0) {
    cgi->getOutputData().append(buf, bytesRead);
    return;
  }
  finishCgi(cgi, false);
}

void Server::finishCgi(CgiProcess *cgi, bool timeout) {
  if (cgi->getInFd() != -1) {
    int inFd = cgi->getInFd();
    cgiPipes.erase(inFd);
    removePollFd(inFd);
    cgi->closeInFd();
  }

  if (cgi->getOutFd() != -1) {
    int OutFd = cgi->getOutFd();
    cgiPipes.erase(OutFd);
    removePollFd(OutFd);
    cgi->closeOutFd();
  }

  int status;
  if (timeout || waitpid(cgi->getPid(), &status, WNOHANG) == 0)
    cgi->killProcess();
  else
    cgi->setFinished(true);

  int clientFd = cgi->getClientFd();
  std::map<int, Connection *>::iterator it = connections.find(clientFd);
  if (it != connections.end()) {
    Connection *connection = it->second;
    if (timeout) {
      connection->getWriteBuffer() =
          "HTTP/1.1 504 Gateway Timeout\r\n"
          "Content-Type: text/plain\r\n"
          "Content-Length: 15\r\n"
          "Connection: close\r\n\r\n"
          "Gateway Timeout";
    } else {
      const std::string &out = cgi->getOutputData();
      if (out.find("\r\n\r\n") != std::string::npos)
        connection->getWriteBuffer() = "HTTP/1.1 200 OK\r\nConnection: close\r\n" + out;
      else
        connection->getWriteBuffer() =
            "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nConnection: close\r\n\r\n" + out;
    }
    connection->setKeepAlive(false);
    connection->setState(CONNECTION_WRITING);
    connection->updateLastActive();

    for (size_t i = 0; i < pollFds.size(); ++i) {
      if (pollFds[i].fd == clientFd) {
        pollFds[i].events = POLLOUT;
        break;
      }
    }
  }
  delete cgi;
}