#pragma once

#include <string.h>
#include <filesystem>
#include <iostream>
#include <random>
#include <unistd.h>
#include <fstream>
#include <sstream>
#include <string>
#include <array>
#include <memory>
#include <cstdio>
#include <cstdlib>

class Isolate {

public:
    Isolate();
    void _copy_binary(const char* binary_path);
    void _enter_jail();
    void _remove_root();

private:
    std::filesystem::path _root_path;

    void _create_root();

};