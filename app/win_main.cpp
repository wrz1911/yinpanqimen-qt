// Windows GUI 入口：不依赖 Qt6EntryPoint（其引用的 __imp___argc 在较新的
// mingw-w64 CRT 中不再导出），改为自己解析命令行后调用 main。
//
// 仅在 WIN32 且未启用 QIMEN_CONSOLE_EXECUTABLE 时参与编译。
#if defined(_WIN32) && !defined(QIMEN_CONSOLE_EXECUTABLE)

#include <windows.h>
#include <shellapi.h>

#include <string>
#include <vector>

extern int main(int argc, char** argv);

namespace {

std::string wide_to_utf8(const wchar_t* w) {
    if (w == nullptr) return {};
    const int len = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
    if (len <= 1) return {};
    std::string out(static_cast<std::size_t>(len - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, -1, out.data(), len, nullptr, nullptr);
    return out;
}

}  // namespace

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    int argc = 0;
    LPWSTR* wargv = CommandLineToArgvW(GetCommandLineW(), &argc);

    std::vector<std::string> args;
    if (wargv != nullptr) {
        args.reserve(static_cast<std::size_t>(argc));
        for (int i = 0; i < argc; ++i) args.push_back(wide_to_utf8(wargv[i]));
        LocalFree(wargv);
    }
    if (args.empty()) args.emplace_back("qimen_app");

    std::vector<char*> argv;
    argv.reserve(args.size() + 1);
    for (auto& a : args) argv.push_back(a.data());
    argv.push_back(nullptr);

    return main(static_cast<int>(args.size()), argv.data());
}

#endif  // _WIN32 && !QIMEN_CONSOLE_EXECUTABLE
