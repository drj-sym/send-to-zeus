// SPDX-License-Identifier: CC0-1.0
#pragma once

#include <string>
#include <vector>

namespace zeus {
struct Point {
    double lat, lon;
    std::string name;
};

struct Route {
    std::string name;
    std::vector<Point> points;
    bool waypointOnly = false;
};

// UTF-8. Errors throw std::runtime_error. validate is offline, check is read-only.
void validate(const std::string& host, const std::string& folder);
std::vector<std::string> list_files(const std::string& host, const std::string& folder);
void create_folder(const std::string& host, const std::string& folder);
void delete_file(const std::string& host, const std::string& folder,
                 const std::string& filename);
void check(const std::string& host, const std::string& folder);
std::string filename_for(const Route& route);
bool exists(const std::string& host, const std::string& folder, const std::string& filename);
enum class Conflict { Fail, Replace, KeepBoth };
std::string upload(const std::string& host, const std::string& folder,
                   const Route& route, Conflict action = Conflict::Fail);
}  // namespace zeus
