#include "isolation.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <fcntl.h>
#include <sched.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {
    constexpr size_t STACK_SIZE = 1024*1024;
    constexpr const char* CGROUP_ROOT = "/sys/fs/cgroup"; 

    void write_file(const std::string& path, const std::string& value){
        std::ofstream f(path);
        if(!f){
            throw std::runtime_error("Failed to open "+path);
        }
        f << value;
        if(!f){
            throw std::runtime_error("failed to write " + value +" to "+path);
        }
    }
}

Isolation::Isolation(IsolationConfig config):config_(std::move(config)), cgroup_path_(std::string(CGROUP_ROOT)+"/"+config_.cgroup_name){ // <-- this is called members initialisation list and is a preferred way of assigning in c++ as it runs before the body and initialises the members with these values rather than first default assigning and then reassigning
    setup_cgroup();
}

Isolation::~Isolation(){
    cleanup_cgroup();
    delete[] stack_;
}

void Isolation::setup_cgroup(){
    if(mkdir(cgroup_path_.c_str(), 0755) != 0 && errno != EEXIST){
        throw std::runtime_error("failed to create cgroup at "+cgroup_path_);
    }

    if(config_.memory_limit_bytes > 0){
        write_file(cgroup_path_ + "/memory.max", std::to_string(config_.memory_limit_bytes));
    }

    if(config_.pids_limit > 0){
        write_file(cgroup_path_ + "/pids.max", std::to_string(config_.pids_limit));
    }
}

void Isolation::add_pid_to_cgroup(pid_t pid){
    write_file(cgroup_path_ + "/cgroup.procs", std::to_string(pid));
}

void Isolation::cleanup_cgroup(){
    rmdir(cgroup_path_.c_str());//best effort cleanup
}

int Isolation::trampoline(void* raw_args){
    auto* args = static_cast<TrampolineArgs*>(raw_args);

    char buf;   
    read(args->sync_read_fd, &buf, 1);
    close(args->sync_read_fd);

    sethostname(args->hostname.c_str(), args->hostname.size());
    int result = args->func(args->arg);
    delete args;
    return result;
}

pid_t Isolation::launch(int (*child_func)(void*), void* arg){
    if(pipe(sync_pipe_) != 0)throw std::runtime_error("failed to create sync pipe");

    stack_  = new char[STACK_SIZE];
     
    auto* args =  new TrampolineArgs{
        child_func,
        arg,
        sync_pipe_[0],
        config_.hostname
    };

    int flags = CLONE_NEWPID | CLONE_NEWUTS | CLONE_NEWNS | CLONE_NEWNET | CLONE_NEWIPC | SIGCHLD;

    child_pid_ = clone(trampoline, stack_ + STACK_SIZE, flags, args);

    add_pid_to_cgroup(child_pid_);

    char go = 'g';
    write(sync_pipe_[1], &go, 1);
    close(sync_pipe_[1]);
    close(sync_pipe_[0]);
    return child_pid_;
}

int Isolation::wait(){
    int status = 0;
    waitpid(child_pid_, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}