#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstring>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// A very small interactive RESP client. It reads a line, splits by whitespace
// and sends an array RESP for the tokens. Prints raw server replies.

static std::vector<std::string> split_ws(const std::string &s)
{
    std::istringstream iss(s);
    std::vector<std::string> out;
    std::string tok;
    while (iss >> tok)
        out.push_back(tok);
    return out;
}

static std::string to_resp_array(const std::vector<std::string> &tokens)
{
    std::ostringstream oss;
    oss << '*' << tokens.size() << "\r\n";
    for (const auto &t : tokens)
    {
        oss << '$' << t.size() << "\r\n";
        oss << t << "\r\n";
    }
    return oss.str();
}

int main(int argc, char **argv)
{
    const char *host = "127.0.0.1";
    int port = 6379;
    if (argc >= 2)
        port = atoi(argv[1]);

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
    {
        perror("socket");
        return 1;
    }

    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, host, &addr.sin_addr);

    if (connect(sock, (sockaddr *)&addr, sizeof(addr)) < 0)
    {
        perror("connect");
        close(sock);
        return 1;
    }

    std::cout << "Connected to Redis at " << host << ":" << port << "\n";
    std::string line;
    while (true)
    {
        std::cout << "> ";
        if (!std::getline(std::cin, line))
            break;
        auto tokens = split_ws(line);
        if (tokens.empty())
            continue;
        if (tokens[0] == "quit" || tokens[0] == "exit")
            break;

        // If the user typed a single token, send it as inline (raw) text
        // so the server will treat it as inline command and can echo it.
        std::string req;
        if (tokens.size() == 1)
        {
            req = tokens[0] + "\r\n";
        }
        else
        {
            req = to_resp_array(tokens);
        }
        ssize_t sent = send(sock, req.data(), req.size(), 0);
        if (sent < 0)
        {
            perror("send");
            break;
        }

        // Read response (simple, not a full RESP parser): read some bytes and print
        char buf[4096];
        ssize_t r = recv(sock, buf, sizeof(buf) - 1, 0);
        if (r <= 0)
        {
            if (r == 0)
                std::cerr << "Server closed connection\n";
            else
                perror("recv");
            break;
        }
        buf[r] = '\0';
        std::cout << buf << std::endl;
    }

    close(sock);
    return 0;
}
