#pragma once

#include <string>
#include <filesystem>

class Isolate {

public:
    Isolate();
    int run(const char* command, char* args[]);
    ~Isolate();

private:
    std::filesystem::path _root_path;

    int _create_root();
    int _copy_binary(const char* binary_path);
    int _grant_permissions();

};