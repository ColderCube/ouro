#include <print>
#include <span>

#define OURO_IMPLEMENTATION
#include "ouro.hpp"

int main(int argc, char *argv[]) {
    ouro::rebuild_self(std::span<char *>(argv, static_cast<size_t>(argc)));
    ouro::Cmd c("echo", "hello world");
    std::println("Hello world!!");
    std::println("Hello from the cmd: {}", c);
    // std::println("Bye world!!");
    std::println("how are you doing my brother {} {}", "this is second ", 1);
    return 0;
}
