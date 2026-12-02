# Apache Pulsar Ruby client

## Installation

This fork doesn't publish a gem named `pulsar-client` to rubygems.org -
that name still belongs to the original upstream project there (only
prereleases, up through `2.6.1.pre.beta.2`). See
[Precompiled gem](#precompiled-gem-x86_64-linux-and-aarch64-linux) below
for the Gemfile this repo's own consumers actually use: precompiled
platform gems from GitHub Packages on `x86_64-linux`/`aarch64-linux`, and
a `git:` source pinned to a release tag everywhere else.

Note: building from source needs libpulsar (for linking) and
libpulsar-dev (for C++ client header files, for compiling) installed
first. This gem's version tracks the libpulsar C++ client version it
vendors, plus a separate revision segment for gem-only changes (see
`lib/pulsar/client/version.rb`) - so version `4.2.0.0` means the gem
currently targets libpulsar `4.2.0`. If your libpulsar is older, it will
fail to compile. If it is newer, it _might_ compile but that is not
guaranteed.

### Precompiled gem (x86_64-linux and aarch64-linux)

For `x86_64-linux` and `aarch64-linux` on Ubuntu 22.04 and newer (glibc's
backwards compatibility means a build against 22.04's glibc also runs on
24.04/26.04) with Ruby 3.4, a precompiled gem is built and pushed to GitHub
Packages, with `libpulsar.so` vendored in. Installing it needs no C++
toolchain and no system `libpulsar` (the Note above doesn't apply to this
variant).

**Status:** live - pushing a `vX.Y.Z` tag builds, smoke-tests, validates
against a real matching-version Pulsar broker, and publishes exactly that
release for both architectures
(`.github/workflows/release-native-gem.yml`'s `publish` job, gated on
`check-tag-version` confirming the tag matches `Pulsar::Client::VERSION`).
Every commit to `master` (and every PR touching the build pipeline) still
runs `build`/`smoke-test`/`live-broker-test` as ongoing CI signal, but only
a tag push actually publishes.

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

Each published version is exactly the tag it came from (e.g. tag
`v4.2.0.0` publishes version `4.2.0.0`, no suffix) - a package registry
won't let you re-publish or overwrite a version that already exists, so a
bad release is always fixed with a new tag (bump `REVISION` for a gem-only
fix, `LIBPULSAR_VERSION` for a libpulsar upgrade), never by re-pushing the
same one.

#### One-time credential setup

Installing from GitHub Packages needs a token with `read:packages` access
to this repository - a separate, narrower scope than the `packages:write`
the publish workflow itself uses, and not the same credential either way.

- **Personal dev machine**: create a [classic PAT](https://github.com/settings/tokens)
  with `read:packages`, then:
  ```
  bundle config https://rubygems.pkg.github.com/get-bridge YOUR_GITHUB_USERNAME:YOUR_TOKEN
  ```
- **CI / production hosts**: use a repository- or org-level secret injected
  as an environment variable at deploy/build time instead of a personal
  PAT, e.g.
  `BUNDLE_RUBYGEMS__PKG__GITHUB__COM="x-access-token:${GITHUB_PACKAGES_TOKEN}"`.

(A `~/.gem/credentials` entry is a different, separate credential store
used by the `gem` CLI itself, e.g. `gem push` - Bundler never reads it, so
it won't authenticate a `bundle install` against this source.)

One Gemfile works, unchanged, for every environment - arm64 dev machines,
amd64 production, and anything else (which falls back to a real source
build, not just a claim of one):

```ruby
# Gemfile
source "https://rubygems.pkg.github.com/get-bridge" do
  install_if -> { RUBY_PLATFORM.match?(/\Ax86_64-linux(-gnu)?\z/) } do
    gem "pulsar-client-x86_64-linux", "~> 4.2", require: "pulsar/client"
  end
  install_if -> { RUBY_PLATFORM.match?(/\Aaarch64-linux(-gnu)?\z/) } do
    gem "pulsar-client-aarch64-linux", "~> 4.2", require: "pulsar/client"
  end
end

install_if -> { !RUBY_PLATFORM.match?(/\A(x86_64|aarch64)-linux(-gnu)?\z/) } do
  gem "pulsar-client", git: "https://github.com/get-bridge/pulsar-client-ruby", tag: "v4.2.0.0", require: "pulsar/client"
end
```

Why it's written this way, not a simpler `if`/ternary picking one gem name
directly in the Gemfile:

- **One shared `Gemfile.lock`, safely.** A plain `if RUBY_PLATFORM...`
  that changes which gem *name* gets declared breaks the moment the
  Gemfile is evaluated on a different architecture than whichever one
  wrote the lockfile - `bundle install --deployment`/`--frozen` (typical
  in CI/production) then fails with "You are trying to install in
  deployment mode after changing your Gemfile." `install_if` instead
  declares *all* the platform-specific gems up front, so the lockfile
  records the same full set regardless of which machine generated it, and
  only actually installs whichever one's predicate is true on the current
  machine.
- **A real fallback, not just a claim of one.** `Gem::Platform.local.cpu`
  reports `"arm64"` on Apple Silicon macOS, not `"aarch64"` (confirmed by
  reading RubyGems' own platform-normalization code) - so a simpler check
  built around that comparison silently installs the *Linux* x86_64 gem
  on a Mac and fails at `require` time. The explicit `RUBY_PLATFORM`
  regex above, plus the separate `install_if` block (outside the GitHub
  Packages `source`) for anything that isn't Linux x86_64/aarch64, is what
  actually falls back to compiling from this repo's source instead.
- **The regexes are anchored.** An unanchored `/x86_64-linux/` also matches
  `x86_64-linux-musl` (e.g. Alpine), which would install a build made for
  glibc that can't load there. `\Ax86_64-linux(-gnu)?\z` (and the aarch64
  equivalent) only matches the actual glibc platform strings this gem
  publishes for, so a musl host correctly falls through to the source-build
  fallback instead.
- **`require: "pulsar/client"` is required, not cosmetic.** Without it,
  `Bundler.require` (what Rails and many apps call to autoload every
  gem) tries to `require "pulsar-client-x86_64-linux"`, fails, retries once
  with dashes turned into slashes (`"pulsar/client/x86_64/linux"`, not a
  real file), and then - since neither attempt is the gem's own name
  un-hyphenated - silently gives up with no error at all. `Pulsar` would
  simply be undefined until the first reference, with nothing in the logs
  explaining why.

**Picking up a new release**: the Gemfile's constraint (`~> 4.2`) allows
patch releases automatically but requires a deliberate bump for the next
minor/major - safe now that releases are tag-triggered, one-shot events
instead of a build on every commit. What actually fixes the installed
version for everyone is the committed `Gemfile.lock`; moving it forward
after a new tag is published is a normal `bundle update
pulsar-client-x86_64-linux` (or the `aarch64-linux` name on an arm64
machine) and a normal PR, same as any other dependency bump.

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
