#include "fileisolation.h"

namespace fs = std::filesystem;

Isolate::Isolate(){
    _create_root();
}

void Isolate::_create_root(){
    const std::string prefix = "/tmp/docker-clone-";
    std::random_device rd;
    std::mt19937 gen(rd());

    std::uniform_int_distribution<> distr(1, 10);

    bool flag = false;

    for(int i=0; i<100; i++){
        int tag = distr(gen);
        std::filesystem::path chtemp = prefix + std::to_string(tag);

        if(!std::filesystem::exists(chtemp)){
            if(std::filesystem::create_directory(chtemp)){
                _root_path = chtemp;
                flag = true;
                break;
            }
        }
    }

    if(!flag){
        std::cerr<<"[FATAL]failed to spawn a root directory\n";
        throw std::runtime_error("failed to spawn a root directory");
    }
}

void Isolate::_copy_binary(const char* binary_path)
{
    fs::path src = binary_path;
    fs::path dest = _root_path / src.relative_path();

    fs::create_directories(dest.parent_path());

    fs::copy_file(
        src,
        dest,
        fs::copy_options::overwrite_existing
    );


    std::string command = "ldd " + src.string();

    FILE* pipe = popen(command.c_str(), "r");

    if (!pipe) {
        throw std::runtime_error("Failed to execute ldd");
    }

    char buffer[4096];

    while (fgets(buffer, sizeof(buffer), pipe)) {

        std::string line(buffer);

        std::size_t arrow = line.find("=>");

        fs::path dependency;

        if (arrow != std::string::npos) {
            std::string rest = line.substr(arrow + 2);

            std::stringstream ss(rest);
            ss >> dependency;
        }
        else {
            std::stringstream ss(line);
            std::string first;
            ss >> first;

            if (!first.empty() && first[0] == '/') {
                dependency = first;
            }
        }

        if (dependency.empty() || !dependency.is_absolute()) {
            continue;
        }

        fs::path dependency_dest =
            _root_path / dependency.relative_path();

        try {
            fs::create_directories(dependency_dest.parent_path());

            fs::copy_file(
                dependency,
                dependency_dest,
                fs::copy_options::overwrite_existing
            );

        }
        catch (const fs::filesystem_error& e) {
            std::cerr << "[Isolation] Failed to copy dependency\n";
        }
    }

    pclose(pipe);
}

void Isolate::_enter_jail(){
    if(chroot(_root_path.c_str()) != 0){
        std::cerr<<"[FATAL] failed to rebase the root\n";
        throw std::runtime_error("failed to rebase the root");
    }

    if(chdir("/") != 0){
        std::cerr<<"[FATAL] failed to enter the new root\n";
        throw std::runtime_error("failed to enter the new root");
    }
}

void Isolate::_remove_root(){
    std::filesystem::remove_all(_root_path);
}