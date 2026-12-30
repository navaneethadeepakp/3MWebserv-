#ifndef CGIPROCESS_HPP
#define CGIPROCESS_HPP

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fcntl.h>
#include <map>
#include <string>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

class CgiProcess {
private:
  int clientFd;
  pid_t pid;
  int inFd;
  int outFd;
  std::string inputData;
  std::string outputData;
  std::time_t startTime;
  bool finished;

  CgiProcess(const CgiProcess &other);
  CgiProcess &operator=(const CgiProcess &other);

public:
  CgiProcess(int clientFd, const std::string &body);
  ~CgiProcess();

  bool start(const std::string &interpreter, const std::string &scriptPath, const std::map<std::string, std::string> &envMap);
  int getClientFd() const;
  pid_t getPid() const;
  int getInFd() const;
  int getOutFd() const;
  std::time_t getStartTime() const;
  bool isFinished() const;

  std::string &getInputData();
  std::string &getOutputData();

  void closeInFd();
  void closeOutFd();
  void setFinished(bool value);
  void killProcess();
};

#endif