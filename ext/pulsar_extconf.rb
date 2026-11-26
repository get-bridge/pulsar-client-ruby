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

    client_header = File.join(include_dir.to_s, 'pulsar', 'Client.h')

    abort 'libpulsar headers not found' unless File.exist?(client_header)
    abort 'libpulsar library not found' unless have_library('pulsar')
  end
end
