#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace log_insight {

struct AnalysisOptions {
    std::size_t top_n{5};
};

struct AnalysisResult {
    std::size_t total_lines{0};
    std::size_t parsed_access_lines{0};
    std::size_t error_lines{0};
    std::map<int, std::size_t> status_counts;
    std::vector<std::pair<std::string, std::size_t>> top_ips;
    std::vector<std::pair<std::string, std::size_t>> top_paths;
};

AnalysisResult analyze_file(const std::string &path, const AnalysisOptions &options);

std::string format_text(const AnalysisResult &result);
std::string format_json(const AnalysisResult &result);

}  // namespace log_insight
