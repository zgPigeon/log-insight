#include "log_insight/LogAnalyzer.hpp"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string &message) {
    if(!condition)
        throw std::runtime_error(message);
}

std::string write_temp_log(const std::string &content) {
    const auto path = std::string{"log-insight-test-"} + std::to_string(std::rand()) + ".log";
    std::ofstream output(path);
    require(static_cast<bool>(output), "failed to create temporary log file");
    output << content;
    return path;
}

void test_analyze_counts_access_log_metrics() {
    const auto path = write_temp_log(
        "127.0.0.1 - - [07/May/2026:10:00:01 +0800] \"GET / HTTP/1.1\" 200 512\n"
        "10.0.0.7 - - [07/May/2026:10:00:05 +0800] \"POST /api/login HTTP/1.1\" 401 128\n"
        "10.0.0.7 - - [07/May/2026:10:00:07 +0800] \"GET /missing HTTP/1.1\" 404 64\n"
        "worker ERROR failed to refresh cache\n");

    log_insight::AnalysisOptions options;
    options.top_n = 2;
    const auto result = log_insight::analyze_file(path, options);
    std::remove(path.c_str());

    require(result.total_lines == 4, "total line count mismatch");
    require(result.parsed_access_lines == 3, "parsed access line count mismatch");
    require(result.error_lines == 3, "error line count mismatch");
    require(result.status_counts.at(200) == 1, "status 200 count mismatch");
    require(result.status_counts.at(401) == 1, "status 401 count mismatch");
    require(result.status_counts.at(404) == 1, "status 404 count mismatch");
    require(result.top_ips.size() == 2, "top IP list size mismatch");
    require(result.top_ips[0].first == "10.0.0.7", "top IP value mismatch");
    require(result.top_ips[0].second == 2, "top IP count mismatch");
    require(result.top_paths[0].first == "/", "top path tie-break mismatch");
}

void test_json_output_escapes_paths() {
    log_insight::AnalysisResult result;
    result.total_lines = 1;
    result.parsed_access_lines = 1;
    result.status_counts[200] = 1;
    result.top_paths.push_back({"/quoted\"path", 1});

    const auto json = log_insight::format_json(result);
    require(json.find("\"total_lines\": 1") != std::string::npos, "missing total_lines JSON field");
    require(json.find("/quoted\\\"path") != std::string::npos, "JSON string was not escaped");
}

}  // namespace

int main() {
    try {
        test_analyze_counts_access_log_metrics();
        test_json_output_escapes_paths();
    } catch(const std::exception &error) {
        std::cerr << "test failed: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
