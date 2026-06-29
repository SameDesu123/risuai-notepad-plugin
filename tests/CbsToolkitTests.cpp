#include "risuai_cbs/CbsToolkit.h"

#include <cassert>
#include <iostream>
#include <string>

namespace {

bool hasError(const risuai::cbs::AnalysisResult& result)
{
    for (const auto& diagnostic : result.diagnostics) {
        if (diagnostic.severity == risuai::cbs::Severity::Error) {
            return true;
        }
    }
    return false;
}

bool hasWarningContaining(const risuai::cbs::AnalysisResult& result, const std::string& needle)
{
    for (const auto& diagnostic : result.diagnostics) {
        if (diagnostic.severity == risuai::cbs::Severity::Warning && diagnostic.message.find(needle) != std::string::npos) {
            return true;
        }
    }
    return false;
}

void testValidNestedExpressions()
{
    const auto result = risuai::cbs::analyze("{{random::{{user}}::{{char}}}}");
    assert(!hasError(result));
    assert(result.expressionCount == 3);
    assert(result.maxDepth == 2);
}

void testConditionalBlock()
{
    const auto result = risuai::cbs::analyze("{{#when::1}}\nHello {{user}}\n{{:else}}\nNo\n{{/when}}");
    assert(!hasError(result));
}

void testMismatchedBlock()
{
    const auto result = risuai::cbs::analyze("{{#when::1}}Hello{{/each}}");
    assert(hasError(result));
}

void testUnclosedExpression()
{
    const auto result = risuai::cbs::analyze("Hello {{user");
    assert(hasError(result));
}

void testDeprecatedAndUnknownWarnings()
{
    const auto deprecated = risuai::cbs::analyze("{{personality}}");
    assert(hasWarningContaining(deprecated, "Deprecated"));

    const auto unknown = risuai::cbs::analyze("{{definitely_unknown_command}}");
    assert(hasWarningContaining(unknown, "Unknown"));
}

void testFormatting()
{
    const std::string input = "{{#when::1}}\nHello\n{{:else}}\nNo\n{{/when}}\n";
    const std::string expected = "{{#when::1}}\n  Hello\n{{:else}}\n  No\n{{/when}}\n";
    assert(risuai::cbs::format(input) == expected);
}

void testSnippets()
{
    assert(risuai::cbs::wrapEscapeBlock("{{user}}").find("{{#escape}}") == 0);
    assert(risuai::cbs::whenBlockSnippet("text").find("{{:else}}") != std::string::npos);
    assert(risuai::cbs::getVariableSnippet() == "{{getvar::name}}");
}

} // namespace

int main()
{
    testValidNestedExpressions();
    testConditionalBlock();
    testMismatchedBlock();
    testUnclosedExpression();
    testDeprecatedAndUnknownWarnings();
    testFormatting();
    testSnippets();

    std::cout << "CbsToolkitTests passed\n";
    return 0;
}
