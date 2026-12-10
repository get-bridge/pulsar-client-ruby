#include "stringmap.hpp"
#include "util.hpp"

namespace Rice::detail
{
  pulsar::StringMap From_Ruby<pulsar::StringMap>::convert(VALUE value)
  {
    Rice::Hash h(value);
    pulsar::StringMap m;
    Rice::Hash::iterator it = h.begin();
    Rice::Hash::iterator end = h.end();
    for(; it != end; ++it) {
      m[NilSafeToS(it->key.value())] = NilSafeToS(it->value.value());
    }
    return m;
  }

  VALUE To_Ruby<pulsar::StringMap>::convert(pulsar::StringMap const& m)
  {
    Rice::Hash h = Rice::Hash();

    pulsar::StringMap::const_iterator it = m.begin();
    pulsar::StringMap::const_iterator end = m.end();
    for(; it != end; ++it) {
      h[BinaryString(it->first)] = BinaryString(it->second);
    }

    // Be clear that calling hash[x]= will have no effect.
    h.freeze();

    return h.value();
  }
}
