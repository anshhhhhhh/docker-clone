#include "subprocess.h"

int executeAsChild(const char* command, char* args[])
{
    pid_t pid = fork();

    if (pid < 0) {
        std::cerr << "[Fatal Error] Fork Failure\n";
        return errno;
    }

    if (pid == 0) {

        execvp(command, args);
        _exit(errno);
    }

    // Parent process
    int status;

    pid_t waited_pid = waitpid(pid, &status, 0);

    if (waited_pid < 0) {
        std::cerr << "[Fatal Error] waitpid Failure\n";
        return errno;
    }

    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }

    if (WIFSIGNALED(status)) {
        return 128 + WTERMSIG(status);
    }

    return -1;
}