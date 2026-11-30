# Apache Pulsar Ruby client

## Installation

Add this line to your application's Gemfile:

```ruby
gem "pulsar-client", "~> 2.6.1.pre.beta"
```

And then execute:

    $ bundle

Or install it yourself as:

    $ gem install pulsar-client --pre

Note #1: You will need libpulsar (for linking) and libpulsar-dev (for
C++ client header files, for compiling) installed first. For both, the
Gem currently targets version 2.6.1. If your libpulsar is older, it will
fail to compile. If it is newer, it _might_ compile is not guaranteed.

Note #2: This is a pre-release version of this Gem. You will need the
`--pre` flag to `gem install` to install it manually, and must include
the `.pre` suffix in the Gemfile to install it via Bundler.

### Precompiled gem (x86_64-linux and aarch64-linux)

For `x86_64-linux` and `aarch64-linux` on Ubuntu 22.04 and newer (glibc's
backwards compatibility means a build against 22.04's glibc also runs on
24.04/26.04) with Ruby 3.4, a precompiled gem is planned to be available via
GitHub Packages, with `libpulsar.so` vendored in. Installing it needs no C++
toolchain and no system `libpulsar` (Note #1 above doesn't apply to this
variant). **Publishing isn't wired up yet** - the snippet below describes
the intended setup once it is.

Add the package registry as a gem source and depend on the gem as usual:

```ruby
# Gemfile
source "https://rubygems.pkg.github.com/get-bridge" do
  gem "pulsar-client", "~> 2.6.1.pre.beta"
end
```

Installing from this source requires GitHub Packages credentials (a
`~/.gem/credentials` entry or `BUNDLE_RUBYGEMS__PKG__GITHUB__COM` env var
with a token that has `read:packages` access to this repository).

A `source ... do ... end` block scopes Bundler's resolution of `pulsar-client`
to *only* that source - by design, to prevent dependency confusion - so
there's no automatic fallback to source compilation for an unsupported
platform, architecture, or Ruby version. Pick one or the other for a given
environment: the GitHub Packages source above where the precompiled gem
covers it, or a plain `gem "pulsar-client", "~> 2.6.1.pre.beta"` (no
`source` block) for the from-source path below everywhere else.

## Usage

Setup and basic `consumer.receive` example:

```ruby
# use a standard Pulsar client config (see https://github.com/apache/pulsar/blob/master/conf/client.conf)
# export PULSAR_CLIENT_CONF=/path/to/your/client/conf/client_conf.conf
# OR, if not present have these in your shell with appropriate values
# export PULSAR_BROKER_URI=pulsar://your-pulsar-broker:6651
# export PULSAR_CERT_PATH=/path/to/your/pulsar-ca.pem
# export PULSAR_AUTH_TOKEN=your-auth-token
# export PULSAR_AUTH_OAUTH2_PARAMS=your-oauth2-params

# PULSAR_CERT_PATH (or a client.conf tlsTrustCertsFilePath) also turns on
# `use_tls`, which upgrades a `pulsar://` or `http://` broker URL to
# `pulsar+ssl://`/`https://` automatically (already-secure URLs are left
# alone). Pass an explicit secure URL if you don't want that rewrite. The
# rewrite keeps the port unchanged, so e.g. `:6650` stays `:6650` even
# though Pulsar's default TLS port is `6651` - set the port explicitly if
# you rely on the TLS default.

# create client using values from environment
client = Pulsar::Client.from_environment

# produce a message on the "hello-world" topic in the "namespace"
# namespace of the "tenant" tenant
topic = "tenant/namespace/topic"
producer = client.create_producer(topic)
producer.send("Hello, world!")

# consumer that message from the topic with an exclusive subscription
# named "hello-consumer"
subscription = "hello-consumer"
consumer = client.subscribe(topic, subscription)

msg = consumer.receive
message = msg.data
puts "got #{message}"
consumer.acknolwedge(msg)
```

Convenience method for listening to messages in a loop:

```ruby
consumer.listen do |message, _, done|
  # process message here; call done to stop the loop.
  # messages are auto-acknowledged.
  puts "got #{message}"
  done.call()
end
```

Convenience method for listening on a separate thread:

```ruby
listenerThread = consumer.listen_in_thread do |message, _, done|
  # process message here; call done to stop the loop.
  # messages are auto-acknowledged.
  puts "got #{message}"
  done.call()
end
# ...
listenerThread.join # wait for the thread to finish
```

(more documentation coming; see TODO.md)

## Development

If you are using `mise`, this repo includes a `mise.toml` pinning the Ruby
version this gem is developed/verified against. Run `mise install` from the
repo root before `bundle install`.

If your ruby is not already compiled with `--enable-shared`, you'll need
to rebuild it. Example for rbenv:

```
CONFIGURE_OPTS="--enable-shared" rbenv install <your ruby version>
```

If you don't already have them installed, you need libpulsar and
automake for the compilation and linking to work. Example with brew:

```
brew install libpulsar automake
```

On Ubuntu, there is no apt package for `libpulsar`. Install the Pulsar C++
client runtime and headers from Apache's release archive, plus build
tools, before running Bundler. For example (swap `deb-x86_64` for
`deb-arm64` on arm64):

```
sudo apt-get update
sudo apt-get install -y automake curl
curl -sSL -o /tmp/apache-pulsar-client.deb https://archive.apache.org/dist/pulsar/pulsar-client-cpp-4.2.0/deb-x86_64/apache-pulsar-client.deb
curl -sSL -o /tmp/apache-pulsar-client-dev.deb https://archive.apache.org/dist/pulsar/pulsar-client-cpp-4.2.0/deb-x86_64/apache-pulsar-client-dev.deb
sudo dpkg -i /tmp/apache-pulsar-client.deb /tmp/apache-pulsar-client-dev.deb
```

If your distro installs `libpulsar` outside standard system paths, pass
the location through extconf options such as
`--with-pulsar-dir=/custom/prefix`.

To verify the Linux build from scratch in a clean container, run:

```
docker run --rm --entrypoint /bin/bash \
  -v "$PWD:/workspace" \
  -w /workspace \
  ubuntu:24.04 \
  -lc 'apt-get update && \
       apt-get install -y automake curl ruby-full build-essential && \
       curl -sSL -o /tmp/apache-pulsar-client.deb https://archive.apache.org/dist/pulsar/pulsar-client-cpp-4.2.0/deb-x86_64/apache-pulsar-client.deb && \
       curl -sSL -o /tmp/apache-pulsar-client-dev.deb https://archive.apache.org/dist/pulsar/pulsar-client-cpp-4.2.0/deb-x86_64/apache-pulsar-client-dev.deb && \
       dpkg -i /tmp/apache-pulsar-client.deb /tmp/apache-pulsar-client-dev.deb && \
       gem install bundler -v 2.6.9 && \
       bundle install && \
       bundle exec rake compile && \
       bundle exec ruby -e "require \"pulsar/client\"; puts Pulsar::Client::VERSION"'
```

Next, run `bin/setup` to install dependencies -- Rice in particular.
Once that successfully completes, you can `rake compile` to build the
extension. It is then ready to use locally.

You can run `bin/console` for an interactive prompt that will
allow you to experiment. You can also run `rake spec` to run the tests.

To install this gem onto your local machine, run `bundle exec rake
install`.

## Contributing

Bug reports and pull requests are welcome on GitHub at
https://github.com/apache/pulsar-client-ruby or
https://github.com/instructure/pulsar-client-ruby.
