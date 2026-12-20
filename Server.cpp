#include "Server.hpp"
#include <cstring>
#include <iostream>
#include <netdb.h>
#include <netinet/in.h>
#include <stdexcept>
#include <sys/socket.h>
#include <sys/types.h>

typedef std::pair<std::string, std::string> IP_Port;

Server::Server()
{
}

Server::~Server()
{
    std::vector<ListenSock *>::iterator it;

    for (it = _listenSocks.begin(); it != _listenSocks.end(); ++it)
    {
        delete *it;
    }
}

static struct addrinfo *doGetAddrInfo(const std::string &strIP,
                                      const std::string &strPort)
{
    struct addrinfo hints;
    struct addrinfo *res;
    const char *interface = strIP.empty() ? NULL : strIP.c_str();

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    int err = getaddrinfo(interface, strPort.c_str(), &hints, &res);
    if (err)
        throw std::runtime_error(strIP + ":" + strPort +
                                 "; getaddrinfo():" + gai_strerror(err));
    return res;
}

static bool checkDup(const IP_Site &innerMap, in_addr_t target)
{
    if (innerMap.find(target) == innerMap.end())
        return false;
    return true;
}

void Server::prepPortTab(const Config &config)
{
    const std::vector<serverBlock *> &file = config.getInfo();
    std::vector<serverBlock *>::const_iterator fit;
    std::vector<IP_Port>::const_iterator sit;

    for (fit = file.begin(); fit != file.end(); ++fit)
    {
        for (sit = (*fit)->_listen.begin(); sit != (*fit)->_listen.end(); ++sit)
        {
            serverBlock *tmpSB = *fit;
            std::string strIP = (*sit).first;
            std::string strPort = (*sit).second;
            struct addrinfo *res;
            res = doGetAddrInfo(strIP, strPort);
            struct sockaddr_in *ipv4 = (struct sockaddr_in *)res->ai_addr;
            const in_addr_t tmpAddr = ipv4->sin_addr.s_addr;
            const in_port_t tmpPort = ipv4->sin_port;
            freeaddrinfo(res);
            if (!checkDup(_portTab[tmpPort], tmpAddr))
                _portTab[tmpPort][tmpAddr] = tmpSB;
        }
    }
}

void Server::prepListen(const Config &config)
{
    prepPortTab(config);
    if (!_portTab.empty())
    {
        std::map<in_port_t, IP_Site>::const_iterator outMap;
        IP_Site::const_iterator inMap;

        for (outMap = _portTab.begin(); outMap != _portTab.end(); ++outMap)
        {
            for (inMap = (*outMap).second.begin();
                 inMap != (*outMap).second.end(); ++inMap)
            {
                const in_port_t tmpPort = (*outMap).first;
                const in_addr_t tmpAddr = (*inMap).first;
                ListenSock *tmp = new ListenSock(tmpPort, tmpAddr);
                try
                {
                    tmp->build();
                    _listenSocks.push_back(tmp);
                }
                catch (const std::exception &e)
                {
                    delete tmp;
                    throw;
                }
                if (!tmpAddr)
                    break;
            }
        }
    }
    if (_listenSocks.empty())
        throw std::runtime_error("No socket created.");
}