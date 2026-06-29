#include "PluginInterface.h"
#include "ScintillaMessages.h"

#include "risuai_cbs/CbsToolkit.h"

#include <algorithm>
#include <string>
#include <vector>

namespace {

constexpr int FuncCount = 8;
NppData g_nppData = {};
FuncItem g_funcItems[FuncCount] = {};

HWND currentScintilla()
{
    int current = 0;
    ::SendMessage(g_nppData._nppHandle, NPPM_GETCURRENTSCINTILLA, 0, reinterpret_cast<LPARAM>(&current));
    return current == 0 ? g_nppData._scintillaMainHandle : g_nppData._scintillaSecondHandle;
}

std::string getDocumentText()
{
    HWND scintilla = currentScintilla();
    const auto length = static_cast<std::size_t>(::SendMessage(scintilla, SCI_GETTEXTLENGTH, 0, 0));
    std::vector<char> buffer(length + 1, '\0');
    ::SendMessage(scintilla, SCI_GETTEXT, static_cast<WPARAM>(buffer.size()), reinterpret_cast<LPARAM>(buffer.data()));
    return std::string(buffer.data(), length);
}

void setDocumentText(const std::string& text)
{
    ::SendMessage(currentScintilla(), SCI_SETTEXT, 0, reinterpret_cast<LPARAM>(text.c_str()));
}

std::pair<intptr_t, intptr_t> selectionRange()
{
    HWND scintilla = currentScintilla();
    auto start = static_cast<intptr_t>(::SendMessage(scintilla, SCI_GETSELECTIONSTART, 0, 0));
    auto end = static_cast<intptr_t>(::SendMessage(scintilla, SCI_GETSELECTIONEND, 0, 0));
    if (start > end) {
        std::swap(start, end);
    }
    return {start, end};
}

std::string getSelectedText()
{
    HWND scintilla = currentScintilla();
    const auto [start, end] = selectionRange();
    if (start == end) {
        return {};
    }

    std::vector<char> buffer(static_cast<std::size_t>(end - start) + 1, '\0');
    Sci_TextRange range = {};
    range.chrg.cpMin = start;
    range.chrg.cpMax = end;
    range.lpstrText = buffer.data();
    ::SendMessage(scintilla, SCI_GETTEXTRANGE, 0, reinterpret_cast<LPARAM>(&range));
    return std::string(buffer.data(), static_cast<std::size_t>(end - start));
}

void replaceSelection(const std::string& text)
{
    ::SendMessage(currentScintilla(), SCI_REPLACESEL, 0, reinterpret_cast<LPARAM>(text.c_str()));
}

void showMessage(const std::string& title, const std::string& body, UINT icon = MB_ICONINFORMATION)
{
    ::MessageBoxA(g_nppData._nppHandle, body.c_str(), title.c_str(), MB_OK | icon);
}

void goToOffset(std::size_t offset)
{
    HWND scintilla = currentScintilla();
    ::SendMessage(scintilla, SCI_GOTOPOS, static_cast<WPARAM>(offset), 0);
    ::SendMessage(scintilla, SCI_SETSEL, static_cast<WPARAM>(offset), static_cast<LPARAM>(offset));
}

void showAnalysis(const risuai::cbs::AnalysisResult& result)
{
    const UINT icon = result.ok() ? MB_ICONINFORMATION : MB_ICONERROR;
    showMessage("Risuai CBS validation", risuai::cbs::summarize(result), icon);
    if (!result.ok()) {
        const auto found = std::find_if(result.diagnostics.begin(), result.diagnostics.end(), [](const auto& diagnostic) {
            return diagnostic.severity == risuai::cbs::Severity::Error;
        });
        if (found != result.diagnostics.end()) {
            goToOffset(found->offset);
        }
    }
}

void validateDocument()
{
    showAnalysis(risuai::cbs::analyze(getDocumentText()));
}

void validateSelection()
{
    const std::string selected = getSelectedText();
    if (selected.empty()) {
        showMessage("Risuai CBS validation", "Select text first, or use Validate Document.");
        return;
    }

    showAnalysis(risuai::cbs::analyze(selected));
}

void formatDocument()
{
    setDocumentText(risuai::cbs::format(getDocumentText()));
}

void formatSelection()
{
    const std::string selected = getSelectedText();
    if (selected.empty()) {
        showMessage("Risuai CBS format", "Select text first, or use Format Document.");
        return;
    }

    replaceSelection(risuai::cbs::format(selected));
}

void wrapSelectionInEscape()
{
    replaceSelection(risuai::cbs::wrapEscapeBlock(getSelectedText()));
}

void insertWhenBlock()
{
    replaceSelection(risuai::cbs::whenBlockSnippet(getSelectedText()));
}

void insertGetVariable()
{
    replaceSelection(risuai::cbs::getVariableSnippet());
}

void about()
{
    showMessage(
        "Risuai CBS",
        "Risuai CBS helper plugin for Notepad++.\n\n"
        "This plugin validates CBS braces and block structure, formats CBS blocks, "
        "and inserts common snippets. It does not execute CBS because Risuai runtime "
        "state is required for real evaluation.");
}

void setCommand(int index, const TCHAR* name, PFUNCPLUGINCMD callback)
{
    _tcscpy_s(g_funcItems[index]._itemName, name);
    g_funcItems[index]._pFunc = callback;
    g_funcItems[index]._cmdID = 0;
    g_funcItems[index]._init2Check = false;
    g_funcItems[index]._pShKey = nullptr;
}

void initializeCommands()
{
    setCommand(0, TEXT("Validate Document"), validateDocument);
    setCommand(1, TEXT("Validate Selection"), validateSelection);
    setCommand(2, TEXT("Format Document"), formatDocument);
    setCommand(3, TEXT("Format Selection"), formatSelection);
    setCommand(4, TEXT("Wrap Selection in #escape"), wrapSelectionInEscape);
    setCommand(5, TEXT("Insert #when Block"), insertWhenBlock);
    setCommand(6, TEXT("Insert getvar"), insertGetVariable);
    setCommand(7, TEXT("About"), about);
}

} // namespace

extern "C" __declspec(dllexport) void setInfo(NppData notpadPlusData)
{
    g_nppData = notpadPlusData;
    initializeCommands();
}

extern "C" __declspec(dllexport) const TCHAR* getName()
{
    return TEXT("Risuai CBS");
}

extern "C" __declspec(dllexport) FuncItem* getFuncsArray(int* nbF)
{
    *nbF = FuncCount;
    return g_funcItems;
}

extern "C" __declspec(dllexport) void beNotified(void*)
{
}

extern "C" __declspec(dllexport) LRESULT messageProc(UINT, WPARAM, LPARAM)
{
    return TRUE;
}

extern "C" __declspec(dllexport) BOOL isUnicode()
{
    return TRUE;
}
