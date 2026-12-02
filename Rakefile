require "rspec/core/rake_task"
require "rake/extensiontask"
require "rake/clean"
require "fileutils"
require "tmpdir"
require "digest"
require_relative "lib/pulsar/client/version"

RSpec::Core::RakeTask.new(:spec)

task :default => [:compile, :spec]

Rake::ExtensionTask.new "bindings" do |ext|
  ext.lib_dir = "lib/pulsar"
end

# Pulsar::Client::LIBPULSAR_VERSION (lib/pulsar/client/version.rb) *is* the
# Apache Pulsar C++ client version precompiled platform gems vendor - that
# file is the single source of truth for it. To upgrade libpulsar: bump
# LIBPULSAR_VERSION there (and reset REVISION to 0), re-fetch the .sha512
# files below from the matching
# https://archive.apache.org/dist/pulsar/pulsar-client-cpp-<version>/<deb_dir>/
# directory, re-run the native gem tasks, and re-verify.

# "deb_dir/filename" => published SHA-512, fetched from Apache's own
# <artifact>.sha512 sidecar files. Verified before extracting: this
# libpulsar.so ends up vendored into every consumer's process.
PULSAR_CPP_SHA512 = {
  "deb-x86_64/apache-pulsar-client.deb" => "8481ee9823e7ebb66789fefdea9c9ba4e6928c8407e05880cda0fa08bd4383cc93e4f0f2e210edbdaf362b1e747d250e22a0780a6a4f19df6f5069c3fe311570",
  "deb-x86_64/apache-pulsar-client-dev.deb" => "25d8a44aab892596e9dd3b08bfe86bcf8434e82bca9fdb689dabea242bec4b2afcc9466de24bde4b8df4124a0c1e965b41e42b938142bf7e1672020bc75ebc8d",
  "deb-arm64/apache-pulsar-client.deb" => "8b048649663aebaf9e3fd19e5475519ee8f52350ccf0fa37a3e85b5486243577bd7a7d5114ef64203f0c64dd0fdc7c3d24229b38de60c1225756d340c4cab581",
  "deb-arm64/apache-pulsar-client-dev.deb" => "fcefec14192dc48432205e70b4fda462b2cd73c60d02d912cddee1bd4aa61bbb400f4e254fd5217d8d2af83b663f5943d53709fc08d5048dfc7340cbea642c5d"
}.freeze

# platform name => Apache release archive's per-arch deb directory name.
NATIVE_GEM_PLATFORMS = {
  "x86_64-linux" => "deb-x86_64",
  "aarch64-linux" => "deb-arm64"
}.freeze

# build_native_gem also removes this itself (in an ensure) right after
# packaging each run, but CLOBBER covers it too: unlike bindings.so, it's
# not something Rake::ExtensionTask's own clean/clobber task knows about,
# and a leftover vendored libpulsar.so would get picked up by a later
# plain `rake compile`'s $ORIGIN rpath.
CLOBBER.include("lib/pulsar/libpulsar.so")

namespace :gem do
  namespace :native do
    NATIVE_GEM_PLATFORMS.each do |platform, deb_dir|
      desc "Build a precompiled #{platform} gem with libpulsar.so vendored in"
      task platform do
        build_native_gem(platform, deb_dir)
      end
    end
  end
end

# Releases are tag-triggered (push a `vX.Y.Z` tag to publish): this is the
# CI gate that fails loudly if the pushed tag doesn't match the gem's own
# version, rather than silently publishing whatever VERSION happens to be.
# GITHUB_REF_NAME is GitHub Actions' own bare-tag-name env var (e.g.
# "v4.2.0") - reused here rather than re-deriving a tag name from
# github.ref with YAML-side string manipulation.
desc "Verify the pushed git tag (GITHUB_REF_NAME) matches Pulsar::Client::VERSION"
task :verify_tag_version do
  tag = ENV["GITHUB_REF_NAME"] or raise "GITHUB_REF_NAME not set (expected on a tag-triggered Actions run)"
  tag_version = tag.sub(/\Av/, "")
  unless tag_version == Pulsar::Client::VERSION
    raise "Tag #{tag} does not match Pulsar::Client::VERSION (#{Pulsar::Client::VERSION})"
  end
  puts "Tag #{tag} matches Pulsar::Client::VERSION"
end

# Builds a precompiled platform gem for the given rubygems platform string,
# vendoring libpulsar.so (fetched from Apache's release archive for the
# given deb_dir, e.g. "deb-x86_64") so the gem needs no system libpulsar or
# C++ toolchain to install. See ext/bindings/extconf.rb's -rpath,$ORIGIN
# flag, which is what lets the vendored .so be found at runtime.
def verify_sha512!(path, deb_dir)
  key = "#{deb_dir}/#{File.basename(path)}"
  expected = PULSAR_CPP_SHA512.fetch(key) { raise "no pinned SHA-512 for #{key}" }
  actual = Digest::SHA512.file(path).hexdigest
  raise "SHA-512 mismatch for #{key}: expected #{expected}, got #{actual}" unless actual == expected
end

def build_native_gem(platform, deb_dir)
  base_url = "https://archive.apache.org/dist/pulsar/pulsar-client-cpp-#{Pulsar::Client::LIBPULSAR_VERSION}/#{deb_dir}"

  Dir.mktmpdir("pulsar-native-gem-#{platform}") do |tmp|
    runtime_deb = File.join(tmp, "apache-pulsar-client.deb")
    dev_deb = File.join(tmp, "apache-pulsar-client-dev.deb")
    sh "curl -fsSL -o #{runtime_deb} #{base_url}/apache-pulsar-client.deb"
    sh "curl -fsSL -o #{dev_deb} #{base_url}/apache-pulsar-client-dev.deb"
    verify_sha512!(runtime_deb, deb_dir)
    verify_sha512!(dev_deb, deb_dir)

    extracted = File.join(tmp, "extracted")
    FileUtils.mkdir_p(extracted)
    sh "dpkg-deb -x #{runtime_deb} #{extracted}"
    sh "dpkg-deb -x #{dev_deb} #{extracted}"

    Rake::Task["clean"].invoke
    Rake::Task["clobber"].invoke
    sh "bundle exec rake compile -- --with-pulsar-dir=#{File.join(extracted, 'usr')}"

    vendored_lib = File.join("lib", "pulsar", "libpulsar.so")
    compiled_ext = File.join("lib", "pulsar", "bindings.so")
    begin
      FileUtils.cp(File.join(extracted, "usr", "lib", "libpulsar.so"), vendored_lib)
      raise "#{compiled_ext} missing after compile" unless File.exist?(compiled_ext)

      # The build picks up absolute, host-specific RUNPATH entries (the
      # building Ruby's own libdir, and --with-pulsar-dir's ephemeral tmp
      # path) ahead of $ORIGIN. Neither means anything on a consumer's
      # machine - strip down to just $ORIGIN, which is what actually finds
      # the vendored libpulsar.so (see ext/bindings/extconf.rb).
      sh "patchelf --set-rpath '$ORIGIN' #{compiled_ext}"
      runpath = `patchelf --print-rpath #{compiled_ext}`.strip
      raise "unexpected RUNPATH after patchelf: #{runpath.inspect}" unless runpath == "$ORIGIN"

      spec = Gem::Specification.load("pulsar-client.gemspec").dup
      # GitHub Packages' RubyGems registry doesn't preserve Gem::Platform
      # metadata at all - confirmed by testing: an explicit `gem install
      # --platform x86_64-linux` against it installed the aarch64 build
      # instead, then failed to load (wrong architecture's machine code).
      # So platform-based distinction has to happen via the gem's own
      # *name* instead, one name per architecture - spec.platform is left
      # at its default ("ruby") since the registry ignores it anyway and
      # setting it would be vestigial at best, misleading at worst.
      spec.name = "pulsar-client-#{platform}"
      spec.extensions = []
      spec.files += [vendored_lib, compiled_ext]
      # rice/rake-compiler are build-time only (extconf.rb's `require
      # "mkmf-rice"`, Rake::ExtensionTask) - nothing at runtime requires
      # either, and this gem ships no extensions to build, so neither gem
      # needs to be installed alongside the precompiled platform gem.
      spec.dependencies.clear
      # bindings.so links libruby.so.3.4 and is tied to that Ruby's ABI, but
      # platform gems are selected by OS/arch only, not Ruby version -
      # without this, e.g. a Ruby 3.3 or 3.5 host would install this gem
      # and get a confusing `require` failure instead of a clean
      # resolution error.
      ruby_minor = RUBY_VERSION.sub(/\.\d+\z/, "")
      spec.required_ruby_version = "~> #{ruby_minor}.0"

      FileUtils.mkdir_p("pkg")
      Gem::Package.build(spec)
      FileUtils.mv("#{spec.full_name}.gem", File.join("pkg", "#{spec.full_name}.gem"))

      puts "Built pkg/#{spec.full_name}.gem"
    ensure
      # Neither file belongs in the working tree once packaging is done
      # (or failed) - a leftover vendored libpulsar.so in particular would
      # get picked up by a later plain `rake compile`'s $ORIGIN rpath.
      FileUtils.rm_f(vendored_lib)
      FileUtils.rm_f(compiled_ext)
    end
  end
end
