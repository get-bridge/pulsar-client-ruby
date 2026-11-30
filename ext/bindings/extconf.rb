require 'mkmf-rice'
require_relative '../pulsar_extconf'

PulsarExtConf.resolve!

$CXXFLAGS += ' -std=c++17 ' unless $CXXFLAGS.include?('-std=')

# Lets a libpulsar.so placed next to bindings.so (e.g. a vendored copy
# bundled into a precompiled platform gem, see Rakefile's native_gem task)
# be found at runtime without needing libpulsar installed system-wide.
# Harmless for a normal from-source build: it's just an extra search path
# that resolves to nothing if there's no libpulsar.so there. $$ORIGIN
# survives Makefile variable expansion as $ORIGIN, then must reach the
# linker un-expanded by the shell - single-quoted so the shell doesn't try
# to expand it as an env var.
$LDFLAGS << %q{ -Wl,-rpath,'$$ORIGIN'}

create_makefile('pulsar/bindings')
