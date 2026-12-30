#include "CgiProcess.hpp"

CgiProcess::CgiProcess(int clientFd, const std::string &body)
    : clientFd(clientFd),
      pid(-1),
      inFd(-1),
      outFd(-1),
      inputData(body),
      startTime(0),
      finished(false) {}

CgiProcess::~CgiProcess() {
  closeInFd();
  closeOutFd();
  if (pid > 0 && !finished)
    killProcess();
}

void CgiProcess::closeInFd() {
  if (inFd != -1) {
    close(inFd);
    inFd = -1;
  }
}

void CgiProcess::closeOutFd() {
  if (outFd != -1) {
    close(outFd);
    outFd = -1;
  }
}

void CgiProcess::killProcess() {
  if (pid > 0) {
    kill(pid, SIGKILL);
    waitpid(pid, NULL, 0);
    pid = -1;
  }
  finished = true;
}

int CgiProcess::getClientFd() const { return clientFd; }
pid_t CgiProcess::getPid() const { return pid; }
int CgiProcess::getInFd() const { return inFd; }
int CgiProcess::getOutFd() const { return outFd; }
std::time_t CgiProcess::getStartTime() const { return startTime; }
bool CgiProcess::isFinished() const { return finished; }

std::string &CgiProcess::getInputData() { return inputData; }
std::string &CgiProcess::getOutputData() { return outputData; }

void CgiProcess::setFinished(bool value) { finished = value; }