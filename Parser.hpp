#ifndef PARSER_HPP
#define PARSER_HPP

#include <string>

class Parser
{
  public:
    Parser();
    ~Parser();
    int parse(std::string buf);

  private:
    Parser(const Parser &other);
    Parser &operator=(const Parser &other);
};

#endif