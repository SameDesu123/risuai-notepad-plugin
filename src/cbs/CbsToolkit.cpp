#include "risuai_cbs/CbsToolkit.h"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace risuai::cbs {
namespace {

struct LocationIndex {
    explicit LocationIndex(std::string_view text)
    {
        lineStarts.push_back(0);
        for (std::size_t i = 0; i < text.size(); ++i) {
            if (text[i] == '\n') {
                lineStarts.push_back(i + 1);
            }
        }
    }

    [[nodiscard]] std::pair<int, int> lineColumn(std::size_t offset) const
    {
        const auto it = std::upper_bound(lineStarts.begin(), lineStarts.end(), offset);
        const auto lineIndex = static_cast<std::size_t>(std::distance(lineStarts.begin(), it) - 1);
        const int line = static_cast<int>(lineIndex + 1);
        const int column = static_cast<int>(offset - lineStarts[lineIndex] + 1);
        return {line, column};
    }

    std::vector<std::size_t> lineStarts;
};

struct OpenExpression {
    std::size_t offset;
    std::size_t contentStart;
};

struct OpenBlock {
    std::string name;
    std::size_t offset;
};

struct ParsedOp {
    std::string op;
    bool empty = false;
    bool comment = false;
};

[[nodiscard]] std::string toLower(std::string_view value)
{
    std::string out(value);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

[[nodiscard]] std::string trim(std::string_view value)
{
    std::size_t begin = 0;
    while (begin < value.size() && std::isspace(static_cast<unsigned char>(value[begin]))) {
        ++begin;
    }

    std::size_t end = value.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }

    return std::string(value.substr(begin, end - begin));
}

[[nodiscard]] bool startsWith(std::string_view value, std::string_view prefix)
{
    return value.size() >= prefix.size() && value.substr(0, prefix.size()) == prefix;
}

[[nodiscard]] bool startsWithBlockName(std::string_view op)
{
    return startsWith(op, "#");
}

[[nodiscard]] ParsedOp parseOperation(std::string_view content)
{
    const std::string lowered = toLower(trim(content));
    if (lowered.empty()) {
        return ParsedOp{"", true, false};
    }
    if (startsWith(lowered, "//")) {
        return ParsedOp{"//", false, true};
    }

    std::size_t end = lowered.size();
    const std::size_t doubleColon = lowered.find("::");
    if (doubleColon != std::string::npos) {
        end = std::min(end, doubleColon);
    }
    const std::size_t space = lowered.find_first_of(" \t\r\n");
    if (space != std::string::npos) {
        end = std::min(end, space);
    }
    const std::size_t singleColon = lowered.find(':');
    if (doubleColon == std::string::npos && singleColon != std::string::npos) {
        static const std::unordered_set<std::string> singleColonOps = {
            "datetimeformat",
            "hidden_key",
            "pick",
            "random",
            "reverse",
            "roll",
        };
        if (singleColonOps.find(lowered.substr(0, singleColon)) != singleColonOps.end()) {
            end = std::min(end, singleColon);
        }
    }

    return ParsedOp{lowered.substr(0, end), false, false};
}

[[nodiscard]] const std::unordered_set<std::string>& knownOps()
{
    static const std::unordered_set<std::string> ops = {
        "/", "/each", "/escape", "/func", "/if", "/if_pure", "/pure", "/pure_display", "/puredisplay", "/when",
        ":else",
        "#each", "#escape", "#func", "#if", "#if_pure", "#pure", "#pure_display", "#puredisplay", "#when",
        "a", "abs", "addvar", "and", "arg", "array", "array_element", "array_length", "array_pop", "array_push",
        "array_shift", "array_splice", "arrayelement", "arraylength", "arraypop", "arraypush", "arrayshift",
        "arraysplice", "asset", "assetlist", "audio", "axmodel", "bg", "blank", "br", "button", "calc",
        "capitalize", "ceil", "char", "char_desc", "char_persona", "chat_index", "comment", "contains", "date",
        "date_time_format", "datetimeformat", "description", "emotion", "emotionlist", "endswith", "equal",
        "example_dialogue", "example_message", "file", "filter", "first_msg_index", "floor", "getglobalvar",
        "getvar", "greater", "greater_equal", "hidden_key", "history", "idle_duration", "image", "img", "inlay",
        "inlayed", "inlayeddata", "is_first_message", "isodate", "isotime", "jbtoggled", "join", "lastcharmessage",
        "lastmessage", "lastmessageid", "lastmessageindex", "lastusermessage", "length", "less", "less_equal",
        "lorebook", "lower", "make_array", "makearray", "maxcontext", "message_date", "message_idle_duration",
        "message_time", "message_time_array", "messages", "model", "module_enabled", "newline", "none", "not",
        "not_equal", "or", "path", "persona", "pick", "position", "prefill_supported", "previous_char_chat",
        "previous_chat_log", "previous_user_chat", "random", "range", "raw", "replace", "reverse", "role", "roll",
        "rollp", "round", "setdefaultvar", "setvar", "slot", "source", "split", "spread", "startswith", "time",
        "tonumber", "trim", "unixtime", "upper", "user", "user_persona", "video", "video-img", "world_info", "?",
    };
    return ops;
}

[[nodiscard]] const std::unordered_map<std::string, std::string>& deprecatedOps()
{
    static const std::unordered_map<std::string, std::string> ops = {
        {"#if", "Use #when instead."},
        {"#if_pure", "Use #when::keep instead."},
        {"#pure", "Use #puredisplay instead."},
        {"/if", "Use /when for new conditional blocks."},
        {"/if_pure", "Use /when for new conditional blocks."},
        {"/pure", "Use /puredisplay instead."},
        {"global_note", "This legacy alias is deprecated in Risuai."},
        {"main_prompt", "This legacy alias is deprecated in Risuai."},
        {"personality", "This legacy alias is deprecated in Risuai."},
        {"pow", "This legacy math command is deprecated in Risuai."},
        {"remaind", "This legacy math command is deprecated in Risuai."},
        {"scenario", "This legacy alias is deprecated in Risuai."},
        {"system_note", "This legacy alias is deprecated in Risuai."},
        {"system_prompt", "This legacy alias is deprecated in Risuai."},
        {"ujb", "This legacy alias is deprecated in Risuai."},
    };
    return ops;
}

[[nodiscard]] std::string canonicalBlock(std::string_view op)
{
    static const std::unordered_map<std::string, std::string> blocks = {
        {"#each", "each"},
        {"#escape", "escape"},
        {"#func", "func"},
        {"#if", "if"},
        {"#if_pure", "if_pure"},
        {"#pure", "pure"},
        {"#pure_display", "puredisplay"},
        {"#puredisplay", "puredisplay"},
        {"#when", "when"},
    };

    const auto found = blocks.find(std::string(op));
    if (found == blocks.end()) {
        return {};
    }
    return found->second;
}

[[nodiscard]] std::string closingBlock(std::string_view op)
{
    if (op == "/") {
        return "/";
    }
    if (!startsWith(op, "/")) {
        return {};
    }

    std::string name(op.substr(1));
    if (name == "pure_display") {
        return "puredisplay";
    }
    return name;
}

void addDiagnostic(
    AnalysisResult& result,
    const LocationIndex& locations,
    Severity severity,
    std::size_t offset,
    std::string message)
{
    const auto [line, column] = locations.lineColumn(offset);
    result.diagnostics.push_back(Diagnostic{severity, offset, line, column, std::move(message)});
}

void inspectExpression(
    AnalysisResult& result,
    const LocationIndex& locations,
    std::vector<OpenBlock>& blocks,
    std::string_view content,
    std::size_t offset)
{
    const ParsedOp parsed = parseOperation(content);
    if (parsed.empty || parsed.comment) {
        return;
    }

    const auto deprecated = deprecatedOps().find(parsed.op);
    if (deprecated != deprecatedOps().end()) {
        addDiagnostic(result, locations, Severity::Warning, offset, "Deprecated CBS command '" + parsed.op + "'. " + deprecated->second);
    } else if (knownOps().find(parsed.op) == knownOps().end()) {
        addDiagnostic(result, locations, Severity::Warning, offset, "Unknown CBS command '" + parsed.op + "'.");
    }

    if (parsed.op == ":else") {
        const bool inWhen = std::any_of(blocks.rbegin(), blocks.rend(), [](const OpenBlock& block) {
            return block.name == "when" || block.name == "if" || block.name == "if_pure";
        });
        if (!inWhen) {
            addDiagnostic(result, locations, Severity::Warning, offset, "{{:else}} is outside a conditional block.");
        }
        return;
    }

    const std::string block = canonicalBlock(parsed.op);
    if (!block.empty()) {
        blocks.push_back(OpenBlock{block, offset});
        return;
    }

    const std::string close = closingBlock(parsed.op);
    if (close.empty()) {
        return;
    }

    if (blocks.empty()) {
        addDiagnostic(result, locations, Severity::Error, offset, "Closing CBS block has no matching opener.");
        return;
    }

    if (close == "/") {
        blocks.pop_back();
        return;
    }

    if (blocks.back().name != close) {
        addDiagnostic(
            result,
            locations,
            Severity::Error,
            offset,
            "Closing CBS block '/" + close + "' does not match open '#" + blocks.back().name + "'.");
        return;
    }

    blocks.pop_back();
}

[[nodiscard]] std::string detectNewline(std::string_view text)
{
    if (text.find("\r\n") != std::string_view::npos) {
        return "\r\n";
    }
    if (text.find('\r') != std::string_view::npos) {
        return "\r";
    }
    return "\n";
}

[[nodiscard]] std::vector<std::string> splitLines(std::string_view text)
{
    std::vector<std::string> lines;
    std::size_t start = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\n') {
            std::size_t end = i;
            if (end > start && text[end - 1] == '\r') {
                --end;
            }
            lines.emplace_back(text.substr(start, end - start));
            start = i + 1;
        } else if (text[i] == '\r') {
            lines.emplace_back(text.substr(start, i - start));
            start = i + 1;
        }
    }
    if (start < text.size() || text.empty()) {
        lines.emplace_back(text.substr(start));
    }
    return lines;
}

[[nodiscard]] std::vector<std::string> operationsOnLine(std::string_view line)
{
    std::vector<std::string> ops;
    std::vector<std::size_t> stack;
    for (std::size_t i = 0; i + 1 < line.size(); ++i) {
        if (line[i] == '{' && line[i + 1] == '{') {
            stack.push_back(i + 2);
            ++i;
        } else if (line[i] == '}' && line[i + 1] == '}' && !stack.empty()) {
            const std::size_t contentStart = stack.back();
            stack.pop_back();
            ops.push_back(parseOperation(line.substr(contentStart, i - contentStart)).op);
            ++i;
        }
    }
    return ops;
}

[[nodiscard]] bool hasTrailingLineBreak(std::string_view text)
{
    return !text.empty() && (text.back() == '\n' || text.back() == '\r');
}

} // namespace

bool AnalysisResult::ok() const
{
    return std::none_of(diagnostics.begin(), diagnostics.end(), [](const Diagnostic& diagnostic) {
        return diagnostic.severity == Severity::Error;
    });
}

AnalysisResult analyze(std::string_view text)
{
    AnalysisResult result;
    const LocationIndex locations(text);
    std::vector<OpenExpression> expressions;
    std::vector<OpenBlock> blocks;

    for (std::size_t i = 0; i < text.size(); ++i) {
        if (i + 1 < text.size() && text[i] == '{' && text[i + 1] == '{') {
            expressions.push_back(OpenExpression{i, i + 2});
            result.maxDepth = std::max(result.maxDepth, static_cast<int>(expressions.size()));
            ++i;
            continue;
        }

        if (i + 1 < text.size() && text[i] == '}' && text[i + 1] == '}') {
            if (expressions.empty()) {
                addDiagnostic(result, locations, Severity::Error, i, "Closing braces '}}' have no matching '{{'.");
                ++i;
                continue;
            }

            const OpenExpression opened = expressions.back();
            expressions.pop_back();
            ++result.expressionCount;
            inspectExpression(result, locations, blocks, text.substr(opened.contentStart, i - opened.contentStart), opened.offset);
            ++i;
        }
    }

    for (const OpenExpression& expression : expressions) {
        addDiagnostic(result, locations, Severity::Error, expression.offset, "Opening braces '{{' are not closed.");
    }

    for (const OpenBlock& block : blocks) {
        addDiagnostic(result, locations, Severity::Error, block.offset, "CBS block '#" + block.name + "' is not closed.");
    }

    return result;
}

std::string format(std::string_view text)
{
    const std::string newline = detectNewline(text);
    const std::vector<std::string> lines = splitLines(text);
    std::ostringstream out;
    int indent = 0;

    for (std::size_t lineIndex = 0; lineIndex < lines.size(); ++lineIndex) {
        const std::string trimmed = trim(lines[lineIndex]);
        const std::vector<std::string> ops = operationsOnLine(trimmed);
        bool accountedFirst = false;

        if (!ops.empty() && !trimmed.empty() && startsWith(trimmed, "{{")) {
            const std::string close = closingBlock(ops.front());
            if (!close.empty() || ops.front() == ":else") {
                indent = std::max(0, indent - 1);
                accountedFirst = true;
            }
        }

        if (!trimmed.empty()) {
            out << std::string(static_cast<std::size_t>(indent) * 2, ' ') << trimmed;
        }

        int nextIndent = indent;
        for (std::size_t i = 0; i < ops.size(); ++i) {
            if (i == 0 && accountedFirst) {
                if (ops[i] == ":else") {
                    ++nextIndent;
                }
                continue;
            }

            if (!canonicalBlock(ops[i]).empty()) {
                ++nextIndent;
                continue;
            }

            if (!closingBlock(ops[i]).empty()) {
                nextIndent = std::max(0, nextIndent - 1);
            }
        }
        indent = nextIndent;

        if (lineIndex + 1 < lines.size() || hasTrailingLineBreak(text)) {
            out << newline;
        }
    }

    return out.str();
}

std::string wrapEscapeBlock(std::string_view selection)
{
    return "{{#escape}}\r\n" + std::string(selection) + "\r\n{{/escape}}";
}

std::string whenBlockSnippet(std::string_view selection)
{
    return "{{#when::condition}}\r\n" + std::string(selection) + "\r\n{{:else}}\r\n\r\n{{/when}}";
}

std::string getVariableSnippet()
{
    return "{{getvar::name}}";
}

const char* severityLabel(Severity severity)
{
    switch (severity) {
    case Severity::Info:
        return "info";
    case Severity::Warning:
        return "warning";
    case Severity::Error:
        return "error";
    }
    return "unknown";
}

std::string summarize(const AnalysisResult& result)
{
    int errors = 0;
    int warnings = 0;
    for (const Diagnostic& diagnostic : result.diagnostics) {
        if (diagnostic.severity == Severity::Error) {
            ++errors;
        } else if (diagnostic.severity == Severity::Warning) {
            ++warnings;
        }
    }

    std::ostringstream out;
    out << "CBS expressions: " << result.expressionCount << "\n";
    out << "Maximum nesting depth: " << result.maxDepth << "\n";
    out << "Errors: " << errors << "\n";
    out << "Warnings: " << warnings;

    if (!result.diagnostics.empty()) {
        out << "\n\n";
        for (std::size_t i = 0; i < result.diagnostics.size(); ++i) {
            const Diagnostic& diagnostic = result.diagnostics[i];
            out << severityLabel(diagnostic.severity) << " at " << diagnostic.line << ":" << diagnostic.column << " - " << diagnostic.message;
            if (i + 1 < result.diagnostics.size()) {
                out << "\n";
            }
        }
    }

    return out.str();
}

} // namespace risuai::cbs
