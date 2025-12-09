//
// Created by erk on 22-11-2025.
//

#ifndef MYFIRSTCPPPROJECT_SESSION_H
#define MYFIRSTCPPPROJECT_SESSION_H
#include <string>
#include <cpr/response.h>

cpr::Response post(const std::string &url, const std::string &contentType, int size);

cpr::Response head(const std::string &url);

#endif //MYFIRSTCPPPROJECT_SESSION_H