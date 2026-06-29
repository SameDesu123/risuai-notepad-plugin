# Risuai CBS Notepad++ Plugin

Notepad++ helper plugin for editing Risuai CBS (Curly Braced Syntax) documents.

The plugin focuses on editor-side checks and snippets:

- validate `{{...}}` brace balance
- validate CBS block pairs such as `{{#when::...}} ... {{/when}}`
- warn about deprecated or unknown CBS command names
- format block indentation
- wrap selected text with `{{#escape}}`
- insert common snippets such as `{{#when::condition}}` and `{{getvar::name}}`

It does not execute CBS. Real CBS execution depends on Risuai runtime state such as character data, chat variables, toggles, assets, and lorebooks.

## Windows Build

This repository is Mac-friendly for development, but the real Notepad++ DLL is built on Windows through GitHub Actions.

1. Push a commit or run the workflow manually.
2. Open the `Build Notepad++ plugin` workflow run.
3. Download the `RisuaiCbs-npp-x64` artifact.
4. Extract the zip.
5. Copy the `RisuaiCbs` folder into your Notepad++ plugin directory.
6. Restart Notepad++.

Typical user plugin directory:

```text
%APPDATA%\Notepad++\plugins\RisuaiCbs\RisuaiCbs.dll
```

## Local Development

On macOS or Linux, build and test the platform-independent CBS core:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

On Windows, CMake also builds `RisuaiCbs.dll`.

## Optional Syntax Highlighting

`extras/RisuaiCBS.udl.xml` is a Notepad++ User Defined Language file. Import it from:

```text
Language > User Defined Language > Define your language... > Import
```

The UDL is optional; the DLL works without it.
