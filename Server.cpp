#include "Server.hpp"
#include <iostream>
#include <stdexcept>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <cstring>

typedef std::pair<std::string, std::string> IP_Port;

Server::Server() {}

Server::~Server()
{
    std::vector<ListenSock *>::iterator it;

    for (it = _listenSocks.begin(); it != _listenSocks.end(); ++it)
    {
        delete *it;
    }
}

static struct addrinfo *do_getaddrinfo(const std::string &str_ip, const std::string &str_port)
{
    struct addrinfo hints;
    struct addrinfo *res;
    const char *interface = str_ip.empty() ? NULL : str_ip.c_str();

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    int err = getaddrinfo(interface, str_port.c_str(), &hints, &res);
    if (err)
        throw std::runtime_error(str_ip + ":" + str_port + "; getaddrinfo():" + gai_strerror(err));
    return res;
}

static bool dup_check(const IP_Site &innerMap, in_addr_t target)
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
            serverBlock *sb_tmp = *fit;
            std::string str_ip = (*sit).first;
            std::string str_port = (*sit).second;
            struct addrinfo *res;
            try
            {
                res = do_getaddrinfo(str_ip, str_port);
                struct sockaddr_in *ipv4 = (struct sockaddr_in *)res->ai_addr;
                const in_addr_t addr_tmp = ipv4->sin_addr.s_addr;
                const in_port_t port_tmp = ipv4->sin_port;
                freeaddrinfo(res);
                if (!dup_check(portTab[port_tmp], addr_tmp))
                {
                    portTab[port_tmp][addr_tmp] = sb_tmp;
                }
            }
            catch (const std::runtime_error &e)
            {
                std::cout << e.what() << std::endl;
            }
        }
    }
}
//
// void Server::prepListen()
//{
//    if (!_location.empty())
//    {
//        std::set<std::pair<std::string, std::string>>::iterator it;
//        _listenSocks.reserve(_location.size());
//        for (it = _location.begin(); it != _location.end(); ++it)
//        {
//            ListenSock *tmp = new ListenSock(*it);
//            try
//            {
//                tmp->build();
//                _listenSocks.push_back(tmp);
//            }
//            catch (const std::runtime_error &e)
//            {
//                delete tmp;
//                std::cerr << e.what() << std::endl;
//            }
//            catch (const std::exception &e)
//            {
//                delete tmp;
//                throw;
//            }
//        }
//    }
//    if (_listenSocks.empty())
//        throw std::runtime_error("No socket created.");
//}