#pragma once
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cerrno>
#include <iostream>

int executeAsChild(const char* command, char* args[]);