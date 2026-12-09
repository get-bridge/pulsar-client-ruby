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

module Pulsar
  class Client
    # Tracks the vendored libpulsar C++ client version directly - this is
    # the single source of truth for that version (see Rakefile's
    # build_native_gem, which requires this constant rather than declaring
    # its own separate one). Bump this when upgrading libpulsar, and reset
    # REVISION to 0 alongside it.
    LIBPULSAR_VERSION = "4.2.0"

    # Bumps independently of LIBPULSAR_VERSION for a gem-only release - a
    # bindings/ext fix, a gemspec change, a Ruby-side wrapper fix - that
    # doesn't change which libpulsar gets vendored. Reset to 0 every time
    # LIBPULSAR_VERSION bumps.
    REVISION = 1

    VERSION = "#{LIBPULSAR_VERSION}.#{REVISION}"
  end
end
