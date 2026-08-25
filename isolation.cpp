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