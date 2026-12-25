// recv()までの動作確認用。提出用ではありません。
#include "Config.hpp"
#include "Server.hpp"
#include <exception>
#include <iostream>

// ---- Configのstub（本物のConfig.cppができたら、ここは消す） ----
Config::Config()
{
    // サイトA: listen 8080; listen 8081;
    info.push_back(new serverBlock);
    info.back()->_listen.push_back(std::make_pair("", "8080"));
    info.back()->_listen.push_back(std::make_pair("", "8081"));

    // サイトB: listen 127.0.0.1:8080; listen 9090;
    info.push_back(new serverBlock);
    info.back()->_listen.push_back(std::make_pair("127.0.0.1", "8080"));
    info.back()->_listen.push_back(std::make_pair("", "9090"));
}

Config::~Config()
{
    for (std::vector<serverBlock *>::iterator it = info.begin();
         it != info.end(); ++it)
        delete *it;
}

const std::vector<serverBlock *> &Config::getInfo() const
{
    return info;
}
// ---- stubここまで ----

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