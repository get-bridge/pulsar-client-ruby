require 'mkmf-rice'
require_relative '../pulsar_extconf'

PulsarExtConf.resolve!

$CXXFLAGS += ' -std=c++17 ' unless $CXXFLAGS.include?('-std=')

create_makefile('pulsar/bindings')
