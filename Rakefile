require "rspec/core/rake_task"
require "rake/extensiontask"

# Rake 10 forwards FileUtils options as a trailing positional Hash, but
# Ruby 3 captures that into *args rather than **kwargs, so FileUtils ends
# up receiving a positional Hash again. Pop it back out as kwargs first.
if RUBY_VERSION >= "3.0"
  module Rake
    module FileUtilsExt
      def mkdir_p(*args, **kwargs, &block)
        kwargs = args.pop if kwargs.empty? && args.last.is_a?(Hash)
        super(*args, **kwargs, &block)
      end

      def chdir(*args, **kwargs, &block)
        kwargs = args.pop if kwargs.empty? && args.last.is_a?(Hash)
        super(*args, **kwargs, &block)
      end

      def cp(*args, **kwargs, &block)
        kwargs = args.pop if kwargs.empty? && args.last.is_a?(Hash)
        super(*args, **kwargs, &block)
      end

      def install(*args, **kwargs, &block)
        kwargs = args.pop if kwargs.empty? && args.last.is_a?(Hash)
        super(*args, **kwargs, &block)
      end
    end
  end
end

RSpec::Core::RakeTask.new(:spec)

task :default => [:compile, :spec]

Rake::ExtensionTask.new "bindings" do |ext|
  ext.lib_dir = "lib/pulsar"
end
