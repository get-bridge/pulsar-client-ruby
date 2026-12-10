#
# Licensed to the Apache Software Foundation (ASF) under one
# or more contributor license agreements.  See the NOTICE file
# distributed with this work for additional information
# regarding copyright ownership.  The ASF licenses this file
# to you under the Apache License, Version 2.0 (the
# "License"); you may not use this file except in compliance
# with the License.  You may obtain a copy of the License at
#
#   http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing,
# software distributed under the License is distributed on an
# "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
# KIND, either express or implied.  See the License for the
# specific language governing permissions and limitations
# under the License.
#

require 'pulsar/bindings'

module Pulsar
  class Message
    module RubySideTweaks
      # The native constructor's "options" parameter must always receive a
      # real Hash (Rice::Hash) - Rice's generic Object parameter type can't
      # be scored against an arbitrary Ruby value for overload resolution
      # purposes, so the default-value/type-check work that used to happen
      # on the C++ side happens here instead, before the native "data,
      # options" overload ever sees it. nil is treated as {} to match the
      # old Rice 2 behavior, where the native side skipped a falsy opts arg.
      def initialize(data, opts = nil)
        opts ||= {}
        raise TypeError, "wrong argument type #{opts.class} (expected Hash)" unless opts.is_a?(Hash)

        super(data, opts)
      end
    end

    prepend RubySideTweaks
  end
end
