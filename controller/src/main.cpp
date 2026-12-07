#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <iostream>
#include <string>
#include <vector>

static bool send_line(int fd, const std::string& line) {
    std::string msg = line + "\n";
    size_t sent = 0;
    while (sent < msg.size()) {
        ssize_t n = send(fd, msg.data() + sent, msg.size() - sent, 0);
        if (n <= 0) return false;
        sent += static_cast<size_t>(n);
    }
    return true;
}

static bool recv_line(int fd, std::string& out) {
    out.clear();
    char c;
    while (true) {
        ssize_t n = recv(fd, &c, 1, 0);
        if (n <= 0) return false;
        if (c == '\n') return true;
        out += c;
    }
}

// Send one request line, read one reply line.
static bool exchange(int fd, const std::string& request, std::string& reply) {
    std::cout << "[controller] sent: " << request << "\n";
    if (!send_line(fd, request)) return false;
    if (!recv_line(fd, reply)) return false;
    std::cout << "[controller] received: " << reply << "\n";
    return true;
}

int main(int argc, char** argv) {
    const char* host = argc > 1 ? argv[1] : "127.0.0.1";
    int port = argc > 2 ? std::stoi(argv[2]) : 9000;

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); return 1; }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));
    if (inet_pton(AF_INET, host, &addr.sin_addr) != 1) {
        std::cerr << "[controller] bad address: " << host << "\n";
        return 1;
    }
    if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("[controller] connect");
        return 1;
    }
    std::cout << "[controller] connected to " << host << ":" << port << "\n";

    std::string reply;
    if (!exchange(fd, "HELLO", reply) || reply != "ACK") {
        std::cerr << "[controller] handshake FAILED\n";
        close(fd);
        return 1;
    }
    std::cout << "[controller] handshake OK\n";

    // Hardcoded rules for the proof of concept: h1 (port 1) <-> h2 (port 2)
    const std::vector<std::string> flows = {
        "ADD_FLOW in_port=1,actions=output:2",
        "ADD_FLOW in_port=2,actions=output:1",
    };
    for (const auto& flow : flows) {
        if (!exchange(fd, flow, reply) || reply != "OK") {
            std::cerr << "[controller] flow install FAILED: " << reply << "\n";
            close(fd);
            return 1;
        }
    }
    std::cout << "[controller] all flows installed\n";

    close(fd);
    return 0;
}
