#pragma once

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <format>
#include <print>
#include <ranges>
#include <source_location>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#ifndef OURO_DEF
#define OURO_DEF
#endif

#ifdef _WIN32
#define OURO_OS_WINDOWS 1
#define OURO_OS_POSIX 0
#else
#define OURO_OS_WINDOWS 0
#define OURO_OS_POSIX 1
#endif
// TODO: Change the source or header to use the these flags
#if defined(__unix__) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#ifdef _WIN32

#else
#include <cstdio>
#include <cstdlib>
#include <error.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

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
    // TODO: Implement the usage of the auto clear or may be a version of
    //       command which can be templated by the user
  private:
    void push_one(std::string s) { args.push_back(std::move(s)); }
    void push_one(std::string_view sv) { args.emplace_back(sv); }
    void push_one(const char *s) { args.emplace_back(s); }
    void push_one(const std::filesystem::path &p) {
        args.push_back(p.string());
    }
};

namespace detail {
template <typename... Args> struct fmt_loc {
    std::format_string<Args...> fmt;
    std::source_location loc;

    template <typename S>
    consteval fmt_loc(const S &s,
                      std::source_location l = std::source_location::current())
        : fmt(s), loc(l) {}
};

} // namespace detail

OURO_DEF void
rebuild_self(std::span<char *> args,
             std::source_location location = std::source_location::current());
OURO_DEF void
rebuild_self(int argc, char **argv,
             std::source_location location = std::source_location::current());
// TODO: Implement it with needs rebuild
// TODO: create a version that takes other files

OURO_DEF bool needs_rebuild(std::string_view source, std::string_view output);

[[noreturn]] inline void
TODO(std::source_location loc = std::source_location::current());

template <typename... Args>
[[noreturn]] void TODO(detail::fmt_loc<std::type_identity_t<Args>...> fl,
                       Args &&...args);
} // namespace ouro
// ############################################################################
//
//                               IMPLEMENTATION
//
// ############################################################################

// For the debugging and the lsp
// #ifndef OURO_IMPLEMENTATION
// #define OURO_IMPLEMENTATION
// #endif

#ifdef OURO_IMPLEMENTATION

// #include <iomanip>

// LINUX includes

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

[[noreturn]] inline void ouro::TODO(std::source_location loc) {
    std::println(stderr, "{}:{}: TODO: not implemented", loc.file_name(),
                 loc.line());
    std::exit(1);
}

// This is based off of how the format string works as once the types are
// deduced by it will set that type to be that most of the cases it would be
// string but while format printing with int would though the error.
// By doing this way we are able to create a generic based on
// std::fmt_loc<int> if we called TODO("check this value out {}", 12)
// which can create a formatted string based on that.
// ref: https://en.cppreference.com/cpp/utility/format/basic_format_string
template <typename... Args>
[[noreturn]] void
ouro::TODO(ouro::detail::fmt_loc<std::type_identity_t<Args>...> fl,
           Args &&...args) {
    std::print(stderr, "{}:{}: TODO: ", fl.loc.file_name(), fl.loc.line());
    std::println(stderr, fl.fmt, std::forward<Args>(args)...);
    std::exit(1);
}

OURO_DEF void ouro::rebuild_self(std::span<char *> args,
                                 std::source_location location) {
    auto file_name = location.file_name();
    auto btime = std::filesystem::last_write_time(args[0]);
    auto ctime = std::filesystem::last_write_time(file_name);
    auto htime = std::filesystem::last_write_time(
        std::source_location::current().file_name());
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
}

OURO_DEF void ouro::rebuild_self(int argc, char **argv,
                                 std::source_location location) {
    ouro::rebuild_self(std::span<char *>(argv, static_cast<size_t>(argc)),
                       location);
}

OURO_DEF bool ouro::needs_rebuild(std::string_view source,
                                  std::string_view output) {
    auto stime = std::filesystem::last_write_time(source);
    auto otime = std::filesystem::last_write_time(output);
    return stime > otime;
}

void ouro::Cmd::run() noexcept {
    pid_t pid = fork();
    if (pid < 0) {
        std::print("cant fork"); // TODO: add the Fatal function
        exit(-1);
    }
    if (pid == 0) {
        std::vector<char *> cmd_args =
            this->args |
            std::views::transform([](std::string &s) { return s.data(); }) |
            std::ranges::to<std::vector>();
        cmd_args.push_back(nullptr);
        auto file = cmd_args.front();
        int err = execvp(file, cmd_args.data());
        if (err < 0) {
            std::println("Error occured {}", std::strerror(errno));
            std::exit(-1);
        }
    } else {
        int status = 0;
        waitpid(pid, &status, 0);
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            std::print(
                "Child didn't exit properly"); // TODO: add the Fatal function
            exit(-1);
        }
    }
}

#endif // OURO_IMPLEMENTATION
