#include "vector.hpp"
#include "util.hpp"

namespace Rice::detail
{
  std::vector<std::string> From_Ruby<std::vector<std::string>>::convert(VALUE value)
  {
    Rice::Array a(value);
    std::vector<std::string> v;
    Rice::Array::iterator it = a.begin();
    Rice::Array::iterator end = a.end();
    for(; it != end; ++it) {
      v.push_back(NilSafeToS(it->value()));
    }
    return v;
  }
}
