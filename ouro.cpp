#include <print>
#include <span>

#define OURO_IMPLEMENTATION
#include "ouro.hpp"

int main(int argc, char *argv[]) {
    ouro::rebuild_self(argc, argv);
    ouro::Cmd c("echo", "hello world from the echo");
    std::println("Hello world!!");
    std::println("The cmd: {}", c);
    c.run();
    ouro::TODO("Hello i forgot to implement this {} ", 12);
    // std::println("Bye world!!");
    std::println("how are you doing my brother {} {}", "this is second ", 1);
    return 0;
}
