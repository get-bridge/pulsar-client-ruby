**[This project is no longer under active development. It has been archived]**

# Apache Pulsar Ruby client

## Installation

Add this line to your application's Gemfile:

```ruby
gem "pulsar-client", "~> 2.6.1.pre"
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
# `use_tls`, which upgrades a `pulsar://` broker URL to `pulsar+ssl://`
# automatically. Pass an explicit `pulsar+ssl://` URL if you don't want
# that rewrite.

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

If you are using `mise` on current macOS, this repo includes a repo-local
Ruby 3.1.7 patch for the missing `socket` extension issue discussed in
`jdx/mise#9703`. Run `mise install` from the repo root before `bundle install`.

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

On Ubuntu, install the Pulsar client runtime and headers plus build
tools before running Bundler. For example:

```
sudo apt-get update
sudo apt-get install -y automake libpulsar libpulsar-dev
```

If your distro installs `libpulsar` outside standard system paths, pass
the location through extconf options such as
`--with-pulsar-dir=/custom/prefix`.

To verify the Linux build in the provided Ubuntu-based container image,
run:

```
docker run --rm --entrypoint /bin/bash \
  -v "$PWD:/workspace" \
  -w /workspace \
  127178877223.dkr.ecr.us-east-2.amazonaws.com/learn-test/learn-base-image:1774966705 \
  -lc 'bundle install && bundle exec rake compile && bundle exec ruby -e "require "'"'pulsar/client'"'"'; puts Pulsar::Client::VERSION"'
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
