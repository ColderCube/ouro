#pragma once

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <iterator>
#include <print>
#include <ranges>
#include <source_location>
#include <span>
#include <string>
#include <vector>

#ifndef OURO_DEF
#define OURO_DEF
#endif

#if defined(_WIN32)
#define OURO_OS_WINDOWS 1
#define OURO_OS_POSIX 0
#else
#define OURO_OS_WINDOWS 0
#define OURO_OS_POSIX 1
#endif

#if defined(__unix__) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#ifdef defined(_WIN32)

#else
#include <stdlib.h>
#include <unistd.h>
#endif // defined(_WIN32)

#define OURO_UNUSED(value) (void)(value)

namespace ouro {

struct Cmd {
    Cmd() = default;

    template <class... Args> explicit Cmd(Args &&...a) { add(a...); }

    template <class... Args> Cmd &add(Args &&...a) {
        args.reserve(args.size() + sizeof...(Args));
        (push_one(std::forward<Args>(a)), ...);
        return *this;
    }

    template <std::ranges::input_range R> Cmd &extend(const R &range) {
        for (const auto &item : range)
            push_one(item);
        return *this;
    }
    Cmd &extend(const Cmd &other) { return extend(other.args); }

    bool empty() const noexcept { return args.empty(); }
    void clear() noexcept { args.clear(); }

    void run() noexcept;

    std::vector<std::string> args;
    bool auto_clear = false;

  private:
    void push_one(std::string s) { args.push_back(std::move(s)); }
    void push_one(std::string_view sv) { args.emplace_back(sv); }
    void push_one(const char *s) { args.emplace_back(s); }
    void push_one(const std::filesystem::path &p) {
        args.push_back(p.string());
    }
};

OURO_DEF void rebuild_self(std::span<char *> args,
                           std::source_location location);

[[noreturn]] inline void TODO(std::string_view msg, std::source_location loc);

} // namespace ouro

// ############################################################################
//
//                               IMPLEMENTATION
//
// ############################################################################

// For the debugging and the lsp
#ifndef OURO_IMPLEMENTATION
#define OURO_IMPLEMENTATION
#endif

#ifdef OURO_IMPLEMENTATION

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <print>
#include <ranges>

// LINUX includes
#include <sys/wait.h>
#include <unistd.h>

template <> struct std::formatter<ouro::Cmd, char> {

    template <class ParseContext>
    constexpr ParseContext::iterator parse(ParseContext &ctx) {
        auto it = ctx.begin();
        return it;
    }

    template <class FmtContext>
    FmtContext::iterator format(const ouro::Cmd &s, FmtContext &ctx) const {
        std::ostringstream out;
        for (std::size_t i = 0; i < s.args.size(); ++i) {
            if (i > 0)
                out << ' ';

            const auto &arg = s.args[i];
            if (arg.empty() ||
                arg.find_first_of(" \t\n\"") != std::string::npos) {
                out << std::quoted(arg);
            } else {
                out << arg;
            }
        }
        return std::ranges::copy(std::move(out).str(), ctx.out()).out;
    }
};

using namespace std::chrono_literals;

[[noreturn]] inline void
TODO(std::string_view msg = "not implemented",
     std::source_location loc = std::source_location::current()) {

    std::println(stderr);
}

OURO_DEF void ouro::rebuild_self(
    std::span<char *> args,
    std::source_location location = std::source_location::current()) {
    // std::println("{}", location.file_name());
    // for (auto arg : args) {
    //   std::println("{}", arg);
    // }
    // C way
    // struct stat st;
    // if (lstat(args[0], &st) == -1) {
    //   perror("lstat");
    //   exit(1);
    // }
    // std::println("Binary Time: {}", ctime(&st.st_mtime));
    // auto binary_time =
    //
    // if (lstat(location.file_name(), &st) == -1) {
    //   perror("lstat");
    //   exit(1);
    // }
    // std::println("Code Time: {}", ctime(&st.st_mtime));
    // std::println("Current Paths travesal is:");
    // for (auto const &dir_entry : std::filesystem::directory_iterator{"./"})
    //     std::println("Path: {}", dir_entry.path().c_str());

    // std::println("checking the code for update");
    auto file_name = location.file_name();
    // std::println("File is: {} from Function: {} at {}:{}",
    // location.file_name(),
    //              location.function_name(), location.line(),
    //              location.column());
    auto btime = std::filesystem::last_write_time(args[0]);
    auto ctime = std::filesystem::last_write_time(file_name);
    auto htime = std::filesystem::last_write_time(
        std::source_location::current().file_name());
    // std::println("{}", btime);
    // std::println("{}", ctime);
    // std::println("{}", btime < ctime);
    // std::println("{}", btime < htime);
    if (btime < htime || btime < ctime) {
        Cmd cmd("clang++", "-std=c++23", "-o", args[0], file_name);
        cmd.run();
        cmd.clear();
        // execvp(args[0], args.data());
        cmd.extend(args);
        cmd.run();
        cmd.clear();
        exit(0);
    }

    // Creating the dir like mkdir -p
    // std::filesystem::create_directories("./build/hello");
}

void ouro::Cmd::run() noexcept {
    pid_t pid = fork();
    if (pid < 0) {
        std::print("cant fork"); // TODO: add the Fatal function
        exit(-1);
    }
    if (pid == 0) {
        auto cmd_args =
            args |
            std::views::transform([](std::string &s) { return s.data(); }) |
            std::ranges::to<std::vector>();
        cmd_args.push_back(nullptr);
        auto file = cmd_args.front();
        execvp(file, cmd_args.data());
    } else {
        int status = 0;
        waitpid(pid, &status, 0);
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            std::print(
                "Child didn't exit properly"); // TODO: add the Fatal function
            exit(1);
        }
    }
}

#endif // OURO_IMPLEMENTATION
