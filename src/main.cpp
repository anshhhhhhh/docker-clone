#include <iostream>
#include <vector>
#include "subprocess.h"

int main(int argc, char* argv[]) {

    if (argc < 4) {
        std::cerr << "Not enough arguments\n";
        return 1;
    }

    std::vector<char*> args;

    for (int i = 3; i < argc; i++) {
        args.push_back(argv[i]);
    }

    args.push_back(nullptr);

    int status = executeAsChild(argv[3], args.data());

    return status;
}