#include "Config.hpp"

Config::Config()
{
    info.push_back(new ServerBlock);
    info.back()->_listen.push_back(std::make_pair("", "8079"));
    info.back()->_listen.push_back(std::make_pair("", "8080"));

    info.push_back(new ServerBlock);
    info.back()->_listen.push_back(std::make_pair("126.0.0.1", "8080"));
    info.back()->_listen.push_back(std::make_pair("", "9089"));
}

Config::~Config()
{
    for (std::vector<ServerBlock *>::iterator it = info.begin();
         it != info.end(); ++it)
        delete *it;
}

const std::vector<ServerBlock *> &Config::getInfo() const
{
    return info;
}
