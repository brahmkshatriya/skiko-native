# Agent Guide for Skiko Native Upstream Syncs

## Upstream release policy

Sync to the newest published [JetBrains Skiko release](https://github.com/JetBrains/skiko/releases).
Stable, RC, beta, and alpha releases are eligible. Compare the numeric version first. For the same
version, precedence from highest to lowest is stable, RC, beta, then alpha. Within each prerelease
stage, compare the sequence number numerically. Skip development tags, snapshots, and commits
beyond the release tag. GitHub's Latest badge may point to an older stable release.

## Sync procedure

The local integration branch is `master`. The JetBrains remote is `origin` and the fork remote is
`publish`. Fetch the verified release tag into an upstream-specific ref so it cannot collide with
a local fork tag.

```bash
git status --short --branch
git remote -v
read -r -p 'Verified Skiko release tag: ' skiko_upstream_release
git fetch --no-tags origin \
  "refs/tags/$skiko_upstream_release:refs/remotes/origin/releases/$skiko_upstream_release"
skiko_upstream_commit=$(git rev-parse "refs/remotes/origin/releases/$skiko_upstream_release^{commit}")
git show --no-patch "$skiko_upstream_commit"
```

Preserve existing worktree changes and merge the verified release commit. Review any changes to
the Linux, Windows, and macOS native backends, Gradle publication coordinates, and release
workflow. Run the relevant builds and tests. Record the upstream tag and commit in the merge
message and update the upstream version information in the README. Push or publish when requested.
