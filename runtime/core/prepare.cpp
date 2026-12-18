/* First-run preparation of the release (generic) build. The release contains no game code: after the game files are installed from the user's own
 * ISO, the Allegrex -> C translator (tools/<name>.py, run by the embedded Python in tools/python) writes the C code of the game into gen/ on the
 * user's machine, and jit.cpp compiles it in memory with TinyCC. This file runs the translator and tells whether its output is up to date. */
#include "hle.h"
#include "util.h"
#include "gameid.h"
#include <stdio.h>
#include <string.h>
#ifndef __linux__
#include <windows.h>
#else
#include "linux_files.h"
#include <spawn.h>
#include <fcntl.h>
#include <sys/wait.h>
#define _wfopen linux_files::open
#endif
#include <string>
#include <vector>

static std::wstring compact_id(const std::string &id) { std::wstring w; for (char c : id) if (c != '-') w += (wchar_t)c; return w; }
static bool is_eu(const std::string &id) { return id.empty() || id == "ULES-00600"; }
static std::string read_text(const std::wstring &path) {
    std::string s; FILE *f = _wfopen(path.c_str(), L"rb"); if (!f) return s;
    char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n); fclose(f);
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}
#ifndef __linux__
static bool file_exists(const std::wstring &p) { DWORD a = GetFileAttributesW(p.c_str()); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }

std::wstring code_dir(const std::string &id) { return exe_dir() + L"gen\\" + (is_eu(id) ? L"" : compact_id(id) + L"\\"); }

#else
static bool file_exists(const std::wstring &name) {
    std::error_code ec;
    return std::filesystem::is_regular_file(linux_files::path(name), ec);
}
std::wstring code_dir(const std::string& id) {
    return exe_dir() + L"gen/" + (is_eu(id) ? L"" : compact_id(id) + L"/");
}
#endif
/* the stamp ties the generated code to the translator that wrote it (tools/translator_version.txt) and to the game version */
static std::string stamp_want(const std::string &id) { return read_text(exe_dir() + L"tools\\translator_version.txt") + "|" + (id.empty() ? "ULES-00600" : id); }
bool code_ready(const std::string &id) {
    std::wstring d = code_dir(id);
    return file_exists(d + L"modulos.tsv") && read_text(d + L"translated.stamp") == stamp_want(id);
}

bool code_prepare(const std::string &id, const std::wstring &data, void (*cb)(double, const wchar_t *, void *), void *ctx, std::wstring *err) {
    auto fail = [&](const std::wstring &m) { if (err) *err = m; fprintf(stderr, "[prepare] %ls\n", m.c_str()); return false; };
#ifndef __linux__
    std::wstring tools = exe_dir() + L"tools\\", py = tools + L"python\\python.exe", tr = tools + L"translator\\", script = tr + L"build_modules.py";
    if (!file_exists(py) || !file_exists(script)) return fail(L"The translator is missing (tools\\python, tools\\translator\\build_modules.py): extract the whole release zip.");
#else
    const auto tools = exe_dir() + L"tools/";
    const auto tr = tools + L"translator/";
    const auto script = tr + L"build_modules.py";
    if (!file_exists(script)) return fail(L"Missing tools/translator/build_modules.py");
#endif
    std::wstring tsv = tr + (is_eu(id) ? L"modules.tsv" : L"modules_" + compact_id(id) + L".tsv");
    if (!file_exists(tsv)) return fail(L"This game version (" + to_wide(id) + L") is not supported by this release yet.");
    int total = 0;
    { std::string t = read_text(tsv); size_t p = 0; while (p < t.size()) { size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size(); if (e > p && t[p] != '#') total++; p = e + 1; } }
    if (total <= 0) total = 1;
#ifndef __linux__
    SetEnvironmentVariableW(L"TF_JOGO", data.c_str());
    SetEnvironmentVariableW(L"TF_VER", is_eu(id) ? nullptr : compact_id(id).c_str());
    SetEnvironmentVariableW(L"TF_TOOLS", nullptr);
    SetEnvironmentVariableW(L"PYTHONIOENCODING", L"utf-8");
    DeleteFileW((code_dir(id) + L"translated.stamp").c_str());

    SECURITY_ATTRIBUTES sa = {sizeof sa, nullptr, TRUE}; HANDLE rd = nullptr, wr = nullptr;
    if (!CreatePipe(&rd, &wr, &sa, 0)) return fail(L"Could not create a pipe for the translator.");
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si = {sizeof si}; si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = wr; si.hStdError = wr; si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    PROCESS_INFORMATION pi = {};
    std::wstring cmd = L"\"" + py + L"\" -u \"" + script + L"\"";
    std::vector<wchar_t> cl(cmd.begin(), cmd.end()); cl.push_back(0);
    BOOL ok = CreateProcessW(nullptr, cl.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, tools.c_str(), &si, &pi);
    CloseHandle(wr);
    if (!ok) { CloseHandle(rd); return fail(L"Could not start the translator."); }
    std::string acc, tail; int done = 0; char b[1024]; DWORD n;
#else
    // Use a private environment and argv. Neither path passes through a shell.
    std::error_code ec;
    auto directory = std::filesystem::absolute(linux_files::path(data), ec);
    if (ec) return fail(L"Invalid data directory");
    std::filesystem::remove(linux_files::path(code_dir(id) + L"translated.stamp"), ec);
    if (ec) return fail(L"Cannot invalidate translation stamp");
    std::vector<std::string> env;
    for (char** item = environ; *item; ++item) {
        std::string v(*item);
        if (v.rfind("TF_JOGO=", 0) && v.rfind("TF_VER=", 0) && v.rfind("TF_TOOLS=", 0) &&
            v.rfind("PYTHONIOENCODING=", 0)) env.push_back(v);
    }
    env.push_back("TF_JOGO=" + directory.string());
    env.push_back("PYTHONIOENCODING=utf-8");
    if (!is_eu(id)) env.push_back("TF_VER=" + to_utf8(compact_id(id)));
    std::vector<char*> vars;
    for (auto& v : env) vars.push_back(v.data());
    vars.push_back(nullptr);
    char python[] = "python3", flag[] = "-u";
    auto file = to_utf8(script);
    char* args[] = {python, flag, file.data(), nullptr};
    int pipefd[2];
    if (pipe2(pipefd, O_CLOEXEC)) return fail(L"Cannot create translator pipe");
    const int rd = pipefd[0], wr = pipefd[1];
    posix_spawn_file_actions_t actions;
    int status = posix_spawn_file_actions_init(&actions);
    pid_t pid{};
    if (!status) {
        status = posix_spawn_file_actions_addchdir_np(&actions, to_utf8(tools).c_str());
        if (!status) status = posix_spawn_file_actions_adddup2(&actions, wr, STDOUT_FILENO);
        if (!status) status = posix_spawn_file_actions_adddup2(&actions, wr, STDERR_FILENO);
        if (!status) status = posix_spawnp(&pid, python, &actions, nullptr, args, vars.data());
        posix_spawn_file_actions_destroy(&actions);
    }
    close(wr);
    if (status) { close(rd); return fail(L"Cannot launch python3"); }
    std::string acc, tail; int done = 0; char b[1024]; ssize_t n;
#endif
    if (cb) cb(0.0, L"Translating the game code (first run only)...", ctx);
#ifdef __linux__
    for (;;) {
        n = read(rd, b, sizeof b);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;
#else
    while (ReadFile(rd, b, sizeof b, &n, nullptr) && n) {
#endif
        acc.append(b, n);
        size_t p;
        while ((p = acc.find('\n')) != std::string::npos) {
            std::string line = acc.substr(0, p); acc.erase(0, p + 1);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            fprintf(stderr, "[prepare] %s\n", line.c_str());
            if (line.compare(0, 7, "recomp ") == 0) {
                std::wstring m = L"Translating " + to_wide(line.substr(7)) + L" (" + std::to_wstring(done + 1) + L"/" + std::to_wstring(total) + L")...";
                if (cb) cb((double)done / total, m.c_str(), ctx);
                done++;
            } else if (!line.empty()) { tail = line; }
        }
    }
#ifndef __linux__
    CloseHandle(rd);
    WaitForSingleObjectEx(pi.hProcess, INFINITE, FALSE);
    DWORD rc = 1; GetExitCodeProcess(pi.hProcess, &rc); CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
#else
    close(rd);
    int result = 0;
    pid_t waited;
    do { waited = waitpid(pid, &result, 0); } while (waited < 0 && errno == EINTR);
    int rc = waited == pid && WIFEXITED(result) ? WEXITSTATUS(result) : 1;
#endif
    if (rc != 0 || !file_exists(code_dir(id) + L"modulos.tsv")) return fail(L"The translator failed" + (tail.empty() ? std::wstring() : L": " + to_wide(tail)) + L" (see the log in logs\\).");
    std::string st = stamp_want(id); FILE *f = _wfopen((code_dir(id) + L"translated.stamp").c_str(), L"wb"); if (f) { fwrite(st.data(), 1, st.size(), f); fclose(f); }
    if (cb) cb(1.0, L"Done", ctx);
    return true;
}
