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
24.04/26.04) with Ruby 3.4, a precompiled gem is built and pushed to GitHub
Packages on every commit to `master`, with `libpulsar.so` vendored in.
Installing it needs no C++ toolchain and no system `libpulsar` (Note #1
above doesn't apply to this variant).

**Status:** the build-and-publish mechanism exists but hasn't done a real
publish yet, and automatic publishing on every `master` push isn't switched
on (see `.github/workflows/release-native-gem.yml`'s `publish` job) until
one manually-triggered run has been confirmed end-to-end. Until then,
nothing is actually published, and this section describes the intended
setup.

**Published as two separate gem names, one per architecture** -
`pulsar-client-x86_64-linux` and `pulsar-client-aarch64-linux` - rather
than one "pulsar-client" platform gem. GitHub Packages' RubyGems registry
doesn't preserve `Gem::Platform` metadata (confirmed by testing: an
explicit `--platform x86_64-linux` install request installed the
`aarch64` build instead, and failed to load), so a separate name per
architecture is the only reliable way to make sure you get the one that
actually matches your machine. `require "pulsar/client"` and all
application code afterward is identical either way - only the Gemfile's
gem name differs by architecture; the installed files underneath have the
same shape.

Each build gets its own version too, since a package registry won't let
you re-publish or overwrite one that already exists: `2.6.1.pre.beta.2.47`,
where `47` is the CI run number that produced it. A later build always has
a higher run number, so `bundle update` reliably finds the newest one.

#### One-time credential setup

Installing from GitHub Packages needs a token with `read:packages` access
to this repository - a separate, narrower scope than the `packages:write`
the publish workflow itself uses, and not the same credential either way.

- **Personal dev machine**: create a [classic PAT](https://github.com/settings/tokens)
  with `read:packages`, then either:
  ```
  bundle config https://rubygems.pkg.github.com/get-bridge YOUR_GITHUB_USERNAME:YOUR_TOKEN
  ```
  or add an entry to `~/.gem/credentials`:
  ```yaml
  :github: Bearer YOUR_TOKEN
  ```
- **CI / production hosts**: use a repository- or org-level secret injected
  as an environment variable at deploy/build time instead of a personal
  PAT, e.g.
  `BUNDLE_RUBYGEMS__PKG__GITHUB__COM="x-access-token:${GITHUB_PACKAGES_TOKEN}"`.

One Gemfile block works on both architectures - pick the right gem name
at `bundle install` time based on the local CPU:

```ruby
# Gemfile
source "https://rubygems.pkg.github.com/get-bridge" do
  pulsar_client_gem = Gem::Platform.local.cpu == "aarch64" ? "pulsar-client-aarch64-linux" : "pulsar-client-x86_64-linux"

  gem pulsar_client_gem, ">= 2.6.1.pre.beta" # dev: float to the newest build
  # gem pulsar_client_gem, "2.6.1.pre.beta.2.47" # production: pin an exact, deliberately-bumped version
end
```

**Local dev (arm64)** - leave the unbounded `">= 2.6.1.pre.beta"` form
above; `bundle update` always grabs the latest published build for
whichever architecture you're on.

**Production (amd64)** - switch to the pinned exact-version line instead,
using the version recorded in `Gemfile.lock`. Bumping it is a normal
dependency-update PR, the same as any other gem version bump - nothing
reaches production just because it was published; someone has to
deliberately move the pin.

Any other platform (macOS, non-3.4 Ruby) falls back to source compilation.
A `source ... do ... end` block scopes Bundler's resolution of a gem to
*only* that source (by design, to prevent dependency confusion), so pick
one or the other per environment: the GitHub Packages source above where
a precompiled gem covers it, or a plain `gem "pulsar-client", "~>
2.6.1.pre.beta"` (no `source` block, the original unscoped gem name) for
the from-source path below everywhere else - not both at once.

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
