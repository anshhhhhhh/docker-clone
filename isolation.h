#pragma once

#include <string>
#include <sys/types.h>

// Configuration for one isolated ("containerized") process.
struct IsolationConfig {
    std::string hostname    =   "container";
    std::string cgroup_name =   "docker-clone-demo";
    long memory_limit_bytes =   0; //0=unlimited
    long pids_limit         =   0; //0=unlimites
};

// Isolation owns the lifecycle of one namespaced + cgroup-limited process.
//
// Responsibilities:
//   - create the cgroup and write its resource limits
//   - clone() a child into new PID/UTS/mount/network/IPC namespaces
//   - guarantee the child is placed in the cgroup BEFORE it runs any
//     real work (via a synchronization pipe)
//   - clean up the cgroup when the Isolation object is destroyed
class Isolation {
public:
    explicit Isolation(IsolationConfig config);
    ~Isolation();

    // Not copyable — it owns a cgroup directory and a running child process.
    Isolation(const Isolation&) = delete;
    Isolation& operator=(const Isolation&) = delete;

    //launches child_func(arg) inside the new namespace + cgroup
    // child_func should exec() something eventually
    //it runs as the "container's PID 1"
    pid_t launch(int (*child_func)(void*), void* arg);

    //blocks until the child exits. Returns its exit status
    int wait();

private:
    void setup_cgroup();
    void add_pid_to_cgroup(pid_t pid);
    void cleanup_cgroup();

    //clone() requires a plain function pointer, so we pass a small
    //trampoline struct through as the arg and unpack it inside
    struct TrampolineArgs {
        int (*func)(void*);
        void* arg;
        int sync_read_fd;
        std::string hostname;
    };

    static int trampoline(void* raw_args);

    IsolationConfig config_;
    std::string cgroup_path_;
    pid_t child_pid_=-1;
    char* stack_ = nullptr;
    int sync_pipe_[2] = {-1, -1};
    
};