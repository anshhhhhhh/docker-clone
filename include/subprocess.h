#pragma once
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cerrno>
#include <iostream>
#include "fileisolation.h"
int executeAsChild(const char* command, char* args[]);