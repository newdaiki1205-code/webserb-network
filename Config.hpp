#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <string>
#include <utility>
#include <vector>

struct ServerBlock
{
    std::vector<std::pair<std::string, std::string>> _listen;
};

class Config
{
  public:
    Config();
    ~Config();

    const std::vector<ServerBlock *> &getInfo() const;

  private:
    Config(const Config &other);
    Config &operator=(const Config &other);

    std::vector<ServerBlock *> info;
};

#endif