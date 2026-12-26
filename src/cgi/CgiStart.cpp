#include "CgiProcess.hpp"

bool CgiProcess::start(const std::string &interpreter, const std::string &scriptPath, const std::map<std::string, std::string> &envMap) {
  int inPipe[2];
  int outPipe[2];

  if (pipe(inPipe) == -1) {
    std::perror("pipe");
    return false;
  }

  if (pipe(outPipe) == -1) {
    std::perror("pipe");
    close(inPipe[0]);
    close(inPipe[1]);
    return false;
  }

  pid = fork();
  if (pid == -1) {
    std::perror("pipe");
    close(inPipe[0]);
    close(inPipe[1]);
    close(outPipe[0]);
    close(outPipe[1]);
    return false;
  }

  if (pid == 0) {
    dup2(inPipe[0], STDIN_FILENO);
    dup2(outPipe[1], STDOUT_FILENO);
    close(inPipe[0]);
    close(inPipe[1]);
    close(outPipe[0]);
    close(outPipe[1]);

    std::string scriptName = scriptPath;
    size_t slash = scriptPath.find_last_of('/');
    if (slash != std::string::npos) {
      std::string dir = scriptPath.substr(0, slash);
      scriptName = scriptPath.substr(slash + 1);
      if (!dir.empty() && chdir(dir.c_str()) == -1)
        exit(1);
    }

    std::vector<char *> argv;
    if (!interpreter.empty())
      argv.push_back(const_cast<char *>(interpreter.c_str()));
    argv.push_back(const_cast<char *>(scriptName.c_str()));
    argv.push_back(NULL);

    std::vector<std::string> envStrings;
    for (std::map<std::string, std::string>::const_iterator it = envMap.begin(); it != envMap.end(); ++it)
      envStrings.push_back(it->first + "=" + it->second);

    std::vector<char *> envp;
    for (size_t i = 0; i < envStrings.size(); ++i)
      envp.push_back(const_cast<char *>(envStrings[i].c_str()));
    envp.push_back(NULL);

    execve(argv[0], &argv[0], &envp[0]);
    std::perror("execve");
    exit(1);
  }

  //   Parent only writes to inPipe[1] and reads from outPipe[0], so Parent closes the 2 ends it doesn't use.
  // Why closing outPipe[1] in Parent is critical: Linux only sends EOF (read == 0) on outPipe[0] when ALL write-ends (outPipe[1]) are closed.
  // When Python exits, Python closes its outPipe[1]. If Parent forgot to close its copy of outPipe[1], read(outFd) would wait forever and never know Python finished!
  close(inPipe[0]);
  close(outPipe[1]);

  inFd = inPipe[1];
  outFd = outPipe[0];          // Saves Parent's 2 pipe fds
  startTime = std::time(NULL); // and the start time (for CGI timeout) inside CgiProcess.

  if (fcntl(inFd, F_SETFL, O_NONBLOCK) == -1 || fcntl(outFd, F_SETFL, O_NONBLOCK) == -1) { // Sets both pipes to non-blocking so Server's poll() loop never freezes! If fcntl fails, kills the child, closes both pipes, and returns false.
    std::perror("fcntl");
    killProcess();
    closeInFd();
    closeOutFd();
    return false;
  }

  if (inputData.empty())
    closeInFd();

  return true;
}