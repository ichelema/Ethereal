#!/usr/bin/env bash
# Fails if main contains a direct commit that the owner did not approve in writing.
# The rule is in docs/DEVELOPMENT_WORKFLOW.md §1.
#
# Usage: direct-commits.sh [<ref> [<base>]]
# Before a direct push to main: direct-commits.sh HEAD
#
# Exit codes: 0 every commit is allowed, 1 a commit is not allowed, 2 the history from
# <base> to <ref> is not available.
set -euo pipefail

ref=${1:-origin/main}
# The commits up to this one are not checked. Only a PR moves it forward, after the owner
# accepted a commit that this script rejects.
base=${2:-fbdedc5e472b9e8c764f4b09df5a06577a13fc59}

if ! git merge-base --is-ancestor "$base" "$ref"; then
  echo "direct-commits: $base is not an ancestor of $ref, or the clone is shallow" >&2
  exit 2
fi

# A line, not a Git trailer: Git ignores a trailer that is not in the last paragraph.
unapproved=$(git rev-list --first-parent --extended-regexp --regexp-ignore-case --invert-grep \
  --grep='^Owner-approved: [0-9]{4}-[0-9]{2}-[0-9]{2}[[:space:]]*$' "$base..$ref")

allowed() {
  local sha=$1
  # GitHub merges a PR as its own committer, a local merge has another one. The title does
  # not count, because the owner can change it when merging.
  if git rev-parse --quiet --verify "$sha^2" > /dev/null; then
    [[ $(git log -1 --format='%cn <%ce>' "$sha") == 'GitHub <noreply@github.com>' ]]
    return
  fi

  # The release commit of `git bumpversion`, which changes only these two files.
  [[ $(git log -1 --format=%s "$sha") =~ ^chore\(release\):\ [0-9]+\.[0-9]+\.[0-9]+$ ]] &&
    git diff --quiet "$sha^" "$sha" -- ':(top,exclude)CMakeLists.txt' ':(top,exclude)CHANGELOG.md'
}

status=0
for sha in $unapproved; do
  if ! allowed "$sha"; then
    git log -1 --format='not allowed: %H %cn %cs %s' "$sha"
    status=1
  fi
done

if [[ $status -eq 0 ]]; then
  echo "direct-commits: every commit after ${base:0:7} is allowed"
fi
exit "$status"
