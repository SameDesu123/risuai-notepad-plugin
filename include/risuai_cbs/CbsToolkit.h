#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace risuai::cbs {

enum class Severity {
    Info,
    Warning,
    Error,
};

struct Diagnostic {
    Severity severity;
    std::size_t offset;
    int line;
    int column;
    std::string message;
};

struct AnalysisResult {
    std::vector<Diagnostic> diagnostics;
    int expressionCount = 0;
    int maxDepth = 0;

    [[nodiscard]] bool ok() const;
};

[[nodiscard]] AnalysisResult analyze(std::string_view text);
[[nodiscard]] std::string format(std::string_view text);
[[nodiscard]] std::string wrapEscapeBlock(std::string_view selection);
[[nodiscard]] std::string whenBlockSnippet(std::string_view selection);
[[nodiscard]] std::string getVariableSnippet();
[[nodiscard]] std::string summarize(const AnalysisResult& result);
[[nodiscard]] const char* severityLabel(Severity severity);

} // namespace risuai::cbs
