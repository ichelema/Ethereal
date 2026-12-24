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
base=${2:-669ad24b8849b96ae459b1e4e9ae3b816117e119}

if ! git merge-base --is-ancestor "$base" "$ref"; then
  echo "direct-commits: $base is not an ancestor of $ref, or the clone is shallow" >&2
  exit 2
fi

allowed() {
  local sha=$1 message subject committer parents path
  message=$(git log -1 --format=%B "$sha")
  subject=$(git log -1 --format=%s "$sha")
  committer=$(git log -1 --format='%cn <%ce>' "$sha")
  parents=$(git log -1 --format=%P "$sha")

  # A line, not a Git trailer: Git ignores a trailer that is not in the last paragraph.
  if grep -Eiq '^Owner-approved: [0-9]{4}-[0-9]{2}-[0-9]{2}[[:space:]]*$' <<< "$message"; then
    return 0
  fi

  # GitHub merges a PR as its own committer, a local merge has another one. The title does
  # not count, because the owner can change it when merging.
  if [[ $parents == *' '* ]]; then
    [[ $committer == 'GitHub <noreply@github.com>' ]]
    return
  fi

  # The release commit of `git bumpversion`.
  [[ $subject =~ ^chore\(release\):\ [0-9]+\.[0-9]+\.[0-9]+$ ]] || return 1
  while IFS= read -r path; do
    [[ $path == CMakeLists.txt || $path == CHANGELOG.md ]] || return 1
  done < <(git diff-tree --no-commit-id --name-only -r "$sha")
}

commits=$(git rev-list --first-parent "$base..$ref")
status=0
for sha in $commits; do
  if ! allowed "$sha"; then
    git log -1 --format='not allowed: %H %cn %cs %s' "$sha"
    status=1
  fi
done

if [[ $status -eq 0 ]]; then
  echo "direct-commits: $(wc -w <<< "$commits") commits after ${base:0:7}, all allowed"
fi
exit "$status"
