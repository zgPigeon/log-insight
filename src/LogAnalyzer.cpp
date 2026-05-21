#include "log_insight/LogAnalyzer.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace log_insight {
namespace {

struct AccessLine {
    std::string ip;
    std::string path;
    int status{0};
};

bool contains_error_word(const std::string &line) {
    static const std::string needle{"error"};
    auto it = std::search(line.begin(), line.end(), needle.begin(), needle.end(),
                          [](char left, char right) {
                              return std::tolower(static_cast<unsigned char>(left)) ==
                                     std::tolower(static_cast<unsigned char>(right));
                          });
    return it != line.end();
}

bool parse_access_line(const std::string &line, AccessLine &parsed) {
    static const std::regex access_pattern(
        R"(^(\S+)\s+\S+\s+\S+\s+\[[^\]]+\]\s+"(\S+)\s+([^"\s]+)[^"]*"\s+(\d{3})\b)");

    std::smatch match;
    if(!std::regex_search(line, match, access_pattern))
        return false;

    parsed.ip = match[1].str();
    parsed.path = match[3].str();
    parsed.status = std::stoi(match[4].str());
    return true;
}

std::vector<std::pair<std::string, std::size_t>>
top_counts(const std::unordered_map<std::string, std::size_t> &counts, std::size_t top_n) {
    std::vector<std::pair<std::string, std::size_t>> items(counts.begin(), counts.end());
    std::sort(items.begin(), items.end(), [](const auto &left, const auto &right) {
        if(left.second != right.second)
            return left.second > right.second;
        return left.first < right.first;
    });
    if(items.size() > top_n)
        items.resize(top_n);
    return items;
}

std::string json_escape(const std::string &value) {
    std::ostringstream out;
    for(char ch : value) {
        switch(ch) {
        case '\\':
            out << "\\\\";
            break;
        case '"':
            out << "\\\"";
            break;
        case '\n':
            out << "\\n";
            break;
        case '\r':
            out << "\\r";
            break;
        case '\t':
            out << "\\t";
            break;
        default:
            out << ch;
        }
    }
    return out.str();
}

}  // namespace

AnalysisResult analyze_file(const std::string &path, const AnalysisOptions &options) {
    std::ifstream input(path);
    if(!input)
        throw std::runtime_error("Unable to open log file: " + path);

    AnalysisResult result;
    std::unordered_map<std::string, std::size_t> ip_counts;
    std::unordered_map<std::string, std::size_t> path_counts;

    std::string line;
    while(std::getline(input, line)) {
        ++result.total_lines;

        AccessLine parsed;
        if(parse_access_line(line, parsed)) {
            ++result.parsed_access_lines;
            ++result.status_counts[parsed.status];
            ++ip_counts[parsed.ip];
            ++path_counts[parsed.path];
            if(parsed.status >= 400)
                ++result.error_lines;
        } else if(contains_error_word(line)) {
            ++result.error_lines;
        }
    }

    result.top_ips = top_counts(ip_counts, options.top_n);
    result.top_paths = top_counts(path_counts, options.top_n);
    return result;
}

std::string format_text(const AnalysisResult &result) {
    std::ostringstream out;
    out << "Total lines: " << result.total_lines << '\n';
    out << "Parsed access lines: " << result.parsed_access_lines << '\n';
    out << "Error lines: " << result.error_lines << '\n';

    out << "\nStatus codes:\n";
    for(const auto &[status, count] : result.status_counts)
        out << "  " << status << ": " << count << '\n';

    out << "\nTop IPs:\n";
    for(const auto &[ip, count] : result.top_ips)
        out << "  " << ip << ": " << count << '\n';

    out << "\nTop paths:\n";
    for(const auto &[path, count] : result.top_paths)
        out << "  " << path << ": " << count << '\n';

    return out.str();
}

std::string format_json(const AnalysisResult &result) {
    std::ostringstream out;
    out << "{\n";
    out << "  \"total_lines\": " << result.total_lines << ",\n";
    out << "  \"parsed_access_lines\": " << result.parsed_access_lines << ",\n";
    out << "  \"error_lines\": " << result.error_lines << ",\n";

    out << "  \"status_counts\": {";
    bool first = true;
    for(const auto &[status, count] : result.status_counts) {
        out << (first ? "\n" : ",\n");
        out << "    \"" << status << "\": " << count;
        first = false;
    }
    out << (first ? "},\n" : "\n  },\n");

    auto write_top = [&out](const char *name, const auto &items) {
        out << "  \"" << name << "\": [";
        for(std::size_t index = 0; index < items.size(); ++index) {
            const auto &[key, count] = items[index];
            out << (index == 0 ? "\n" : ",\n");
            out << "    {\"value\": \"" << json_escape(key) << "\", \"count\": " << count << "}";
        }
        out << (items.empty() ? "]" : "\n  ]");
    };

    write_top("top_ips", result.top_ips);
    out << ",\n";
    write_top("top_paths", result.top_paths);
    out << "\n}\n";
    return out.str();
}

}  // namespace log_insight
