#!/usr/bin/env bash
# The submodules a workflow's build needs, signed in with the workflow's token (GH_TOKEN) and retried: GitHub
# refuses some anonymous clones from its macOS runners ("could not read Username"), public repositories included.
set -euo pipefail

# for these git processes and their children alone: nothing written into a config file
export GIT_CONFIG_COUNT=1
export GIT_CONFIG_KEY_0=http.https://github.com/.extraheader
GIT_CONFIG_VALUE_0="AUTHORIZATION: basic $(printf 'x-access-token:%s' "${GH_TOKEN:?}" | base64 | tr -d '\n')"
export GIT_CONFIG_VALUE_0

retry() {
    local try
    for try in 1 2 3; do
        "$@" && return
        echo "failed (try $try): $*" >&2
        sleep $((try * 15))
    done
    "$@"
}

# (a no-op where actions/checkout has fetched them already)
retry git submodule update --init --depth 1
retry git -C third_party/parallel-gs submodule update --init Granite
retry git -C third_party/parallel-gs/Granite submodule update --init third_party/volk third_party/khronos/vulkan-headers
