// recv()までの動作確認用。提出用ではありません。
#include "Config.hpp"
#include "Server.hpp"
#include <exception>
#include <iostream>

int main()
{
    try
    {
        Config config; // Serverより先に作る（Serverより長く生きる必要がある）
        Server server;

        server.servInit(config);
        std::cout << "listening on 8080, 8081, 9090 (Ctrl+C to stop)"
                  << std::endl;
        server.eventLoop();
    }
    catch (const std::exception &e)
    {
        std::cerr << "Fatal: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}