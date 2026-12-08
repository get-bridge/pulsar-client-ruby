#ifndef __PULSAR_RUBY_CLIENT_STRINGMAP_HPP
#define __PULSAR_RUBY_CLIENT_STRINGMAP_HPP

#include <rice/rice.hpp>
#include <pulsar/Client.h>

namespace Rice::detail
{
  template<>
  class From_Ruby<pulsar::StringMap>
  {
  public:
    From_Ruby() = default;
    explicit From_Ruby(Arg* arg) : arg_(arg) {}

    pulsar::StringMap convert(VALUE value);

  private:
    Arg* arg_ = nullptr;
  };

  template<>
  class To_Ruby<pulsar::StringMap>
  {
  public:
    To_Ruby() = default;
    explicit To_Ruby(Arg* arg) : arg_(arg) {}

    VALUE convert(pulsar::StringMap const& m);

  private:
    Arg* arg_ = nullptr;
  };
}

#endif
