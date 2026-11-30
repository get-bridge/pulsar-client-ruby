require "rspec/core/rake_task"
require "rake/extensiontask"
require "fileutils"
require "tmpdir"

RSpec::Core::RakeTask.new(:spec)

task :default => [:compile, :spec]

Rake::ExtensionTask.new "bindings" do |ext|
  ext.lib_dir = "lib/pulsar"
end

# The Apache Pulsar C++ client version precompiled platform gems vendor.
# Bump this, re-run the native gem tasks below, and re-verify to upgrade.
PULSAR_CPP_VERSION = "4.2.0"

# platform name => Apache release archive's per-arch deb directory name.
# Add "aarch64-linux" => "deb-arm64" here once that platform is verified.
NATIVE_GEM_PLATFORMS = {
  "x86_64-linux" => "deb-x86_64"
}.freeze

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

# Builds a precompiled platform gem for the given rubygems platform string,
# vendoring libpulsar.so (fetched from Apache's release archive for the
# given deb_dir, e.g. "deb-x86_64") so the gem needs no system libpulsar or
# C++ toolchain to install. See ext/bindings/extconf.rb's -rpath,$ORIGIN
# flag, which is what lets the vendored .so be found at runtime.
def build_native_gem(platform, deb_dir)
  base_url = "https://archive.apache.org/dist/pulsar/pulsar-client-cpp-#{PULSAR_CPP_VERSION}/#{deb_dir}"

  Dir.mktmpdir("pulsar-native-gem-#{platform}") do |tmp|
    runtime_deb = File.join(tmp, "apache-pulsar-client.deb")
    dev_deb = File.join(tmp, "apache-pulsar-client-dev.deb")
    sh "curl -sSL -o #{runtime_deb} #{base_url}/apache-pulsar-client.deb"
    sh "curl -sSL -o #{dev_deb} #{base_url}/apache-pulsar-client-dev.deb"

    extracted = File.join(tmp, "extracted")
    FileUtils.mkdir_p(extracted)
    sh "dpkg-deb -x #{runtime_deb} #{extracted}"
    sh "dpkg-deb -x #{dev_deb} #{extracted}"

    Rake::Task["clean"].invoke
    Rake::Task["clobber"].invoke
    sh "bundle exec rake compile -- --with-pulsar-dir=#{File.join(extracted, 'usr')}"

    vendored_lib = File.join("lib", "pulsar", "libpulsar.so")
    FileUtils.cp(File.join(extracted, "usr", "lib", "libpulsar.so"), vendored_lib)
    compiled_ext = File.join("lib", "pulsar", "bindings.so")
    raise "#{compiled_ext} missing after compile" unless File.exist?(compiled_ext)

    spec = Gem::Specification.load("pulsar-client.gemspec").dup
    spec.platform = Gem::Platform.new(platform)
    spec.extensions = []
    spec.files += [vendored_lib, compiled_ext]
    # rice/rake-compiler are build-time only (extconf.rb's `require
    # "mkmf-rice"`, Rake::ExtensionTask) - nothing at runtime requires
    # either, and this gem ships no extensions to build, so neither gem
    # needs to be installed alongside the precompiled platform gem.
    spec.dependencies.clear

    FileUtils.mkdir_p("pkg")
    Gem::Package.build(spec)
    FileUtils.mv("#{spec.full_name}.gem", File.join("pkg", "#{spec.full_name}.gem"))

    puts "Built pkg/#{spec.full_name}.gem"
  end
end
