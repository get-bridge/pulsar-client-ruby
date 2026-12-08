#include "stringmap.hpp"

namespace Rice::detail
{
  pulsar::StringMap From_Ruby<pulsar::StringMap>::convert(VALUE value)
  {
    Rice::Hash h(value);
    pulsar::StringMap m;
    Rice::Hash::iterator it = h.begin();
    Rice::Hash::iterator end = h.end();
    for(; it != end; ++it) {
      // it->value.to_s() would throw if the entry's value is nil: to_s()
      // goes through Object::validated_value(), which rejects Qnil. Read
      // the raw VALUE first so a nil property value stringifies to "" as
      // it would under plain Ruby, rather than raising.
      VALUE rawValue = it->value.value();
      m[it->key.to_s().str()] = NIL_P(rawValue) ? "" : Rice::Object(rawValue).to_s().str();
    }
    return m;
  }

  VALUE To_Ruby<pulsar::StringMap>::convert(pulsar::StringMap const& m)
  {
    Rice::Hash h = Rice::Hash();

    pulsar::StringMap::const_iterator it = m.begin();
    pulsar::StringMap::const_iterator end = m.end();
    for(; it != end; ++it) {
      h[Rice::String(it->first)] = Rice::String(it->second);
    }

    // Be clear that calling hash[x]= will have no effect.
    h.freeze();

    return h.value();
  }
}
