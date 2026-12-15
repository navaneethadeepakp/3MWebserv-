#include "Connection.hpp"

Connection::Connection(int fd, int listenPort) : fd(fd), listenPort(listenPort), keepAlive(true), lastActive(std::time(NULL)), state(CONNECTION_READING) {}

Connection::~Connection() {}

int Connection::getFd() const { return fd; }

int Connection::getListenPort() const { return listenPort; }

std::string &Connection::getReadBuffer() { return readBuffer; }

std::string &Connection::getWriteBuffer() { return writeBuffer; }

ConnectionState Connection::getState() const { return state; }

std::time_t Connection::getLastActivity() const { return lastActive; }

bool Connection::isKeepAlive() const { return keepAlive; }

void Connection::setState(ConnectionState newState) { state = newState; }

void Connection::setKeepAlive(bool value) { keepAlive = value; }

void Connection::updateLastActive() { lastActive = std::time(NULL); }

void Connection::resetForNextResponse() {
  readBuffer.clear();
  writeBuffer.clear();
  state = CONNECTION_READING;
  updateLastActive();
}