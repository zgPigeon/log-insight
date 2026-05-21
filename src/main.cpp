#include "log_insight/LogAnalyzer.hpp"

#include <CLI/CLI.hpp>

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char **argv) {
    CLI::App app{"Analyze server log files"};

    std::string input_file;
    std::size_t top_n{5};
    bool json_output{false};

    auto *analyze = app.add_subcommand("analyze", "Analyze an access log file");
    analyze->add_option("file", input_file, "Path to the log file")
        ->required()
        ->check(CLI::ExistingFile);
    analyze->add_option("--top", top_n, "Number of top IPs and paths to show")
        ->default_val(top_n)
        ->check(CLI::PositiveNumber);
    analyze->add_flag("--json", json_output, "Print JSON output");

    app.require_subcommand(1);

    CLI11_PARSE(app, argc, argv);

    try {
        log_insight::AnalysisOptions options;
        options.top_n = top_n;
        const auto result = log_insight::analyze_file(input_file, options);
        std::cout << (json_output ? log_insight::format_json(result)
                                  : log_insight::format_text(result));
    } catch(const std::exception &error) {
        std::cerr << "log-insight: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
