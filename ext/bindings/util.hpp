#ifndef __PULSAR_RUBY_CLIENT_UTIL_HPP
#define __PULSAR_RUBY_CLIENT_UTIL_HPP

#include <rice/rice.hpp>
#include <rice/stl.hpp>
#include <pulsar/Client.h>

using namespace pulsar;

void CheckResult(Result res);

void bind_errors(Rice::Module& module);

// Rice::Object::to_s() (and rb_type()) goes through Object::validated_value(),
// which throws std::runtime_error for Qnil. Ruby's own nil.to_s is "", so this
// reads the raw VALUE first and maps nil to "" to match that instead of
// raising.
std::string NilSafeToS(VALUE value);

// Rice::String(std::string) and Rice::detail::to_ruby(std::string) tag the
// result as UTF-8 or Encoding.default_external respectively, neither of which
// is safe for arbitrary binary payloads (message data, properties, keys).
// This builds an ASCII-8BIT (binary-safe) Ruby string instead, regardless of
// its actual byte content.
Rice::String BinaryString(const std::string& s);

#endif
