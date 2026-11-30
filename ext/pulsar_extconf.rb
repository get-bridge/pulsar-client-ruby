require 'rbconfig'

# Shared libpulsar discovery for ext/bindings/extconf.rb and
# spec/pulsar/ext/extconf.rb, so the two extensions can't drift apart.
# Must be required after 'mkmf-rice', since it relies on mkmf's
# with_config/dir_config/have_library helpers.
module PulsarExtConf
  # Only the Apple Silicon Homebrew prefix is listed here; the Intel
  # Homebrew prefix (/usr/local/opt/libpulsar) is deliberately left out
  # since we no longer build or test on Intel Macs. Pass --with-pulsar-dir
  # for that, or any other non-default layout.
  DEFAULT_PULSAR_DIRS = if RbConfig::CONFIG['host_os'] =~ /darwin/
    ['/opt/homebrew/opt/libpulsar']
  else
    ['/usr', '/usr/local']
  end.freeze

  def self.existing_dir(paths)
    paths.find { |path| path && File.directory?(path) }
  end

  # The C++ compiler's own default include search path (honors CPATH,
  # MacPorts, Intel Homebrew, etc.). mkmf's own find_header/have_header
  # can't be used for this: they always compile the check as C, not C++
  # (mkmf hard-codes the conftest source to conftest.c), and
  # pulsar/Client.h is a C++-only header - pointing find_header at e.g.
  # /usr/include fails there with "cstdint: No such file or directory"
  # even though the header is right there, because a plain C compiler
  # doesn't have the C++ standard library headers on its search path.
  def self.compiler_default_include_dirs
    cxx = RbConfig::CONFIG['CXX'] || 'c++'
    output = `echo | #{cxx} -E -Wp,-v -xc++ - 2>&1`
    output.lines(chomp: true)
          .drop_while { |line| !line.start_with?('#include <...> search starts here') }
          .drop(1)
          .take_while { |line| !line.start_with?('End of search list') }
          .map(&:strip)
  rescue StandardError
    []
  end

  # Resolves libpulsar's include/lib dirs (via --with-pulsar-dir or the
  # platform defaults above) and aborts the extconf run if the headers or
  # library can't be found.
  def self.resolve!
    pulsar_dir = with_config('pulsar-dir') || existing_dir(DEFAULT_PULSAR_DIRS)

    include_dir, = dir_config(
      'pulsar',
      pulsar_dir && File.join(pulsar_dir, 'include'),
      pulsar_dir && File.join(pulsar_dir, 'lib')
    )

    candidate_dirs = [include_dir, *compiler_default_include_dirs].compact
    header_found = candidate_dirs.any? { |dir| File.exist?(File.join(dir, 'pulsar', 'Client.h')) }

    abort 'libpulsar headers not found' unless header_found
    abort 'libpulsar library not found' unless have_library('pulsar')
  end
end
