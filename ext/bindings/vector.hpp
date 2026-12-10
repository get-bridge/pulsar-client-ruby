#ifndef __PULSAR_RUBY_CLIENT_VECTOR_HPP
#define __PULSAR_RUBY_CLIENT_VECTOR_HPP

#include <rice/rice.hpp>
#include <pulsar/Client.h>

namespace Rice::detail
{
  template<>
  class From_Ruby<std::vector<std::string>>
  {
  public:
    From_Ruby() = default;
    explicit From_Ruby(Arg* arg) : arg_(arg) {}

    std::vector<std::string> convert(VALUE value);

  private:
    Arg* arg_ = nullptr;
  };
}

#endif
