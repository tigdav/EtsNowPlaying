# Maintaining the fork

How this fork is built, released and kept in sync with
[jxhnch/EtsNowPlaying](https://github.com/jxhnch/EtsNowPlaying). Only for maintainers of the fork.

## Branches

| Branch | Content |
|---|---|
| `main` | an unchanged copy of upstream `main` (only fast-forwarded from upstream) |
| `gamepad` | the fork: upstream plus the gamepad media control, CI and fork docs (default branch) |
| `pr/gamepad-media-control` | the base gamepad control, built on upstream `main`, for the first pull request |
| `pr/gamepad-source-switch` | the source switch, built on `pr/gamepad-media-control`, for the second pull request |

Remotes: `upstream` = jxhnch/EtsNowPlaying (push disabled locally), `origin` = the fork. Published branches are never
rebased or force-pushed, except the `pr/*` branches as described below.

## One-time setup after creating the fork

1. Actions: GitHub keeps workflows of a new fork disabled. Open the **Actions** tab and enable them.
2. Settings → Actions → General → Workflow permissions: **Read repository contents** (the release workflow asks for
   its own write permission).
3. Settings → General: default branch **`gamepad`**. Enable **Issues** if users of the fork should report there.

## Building a DLL for testing

Every push to `gamepad` or `pr/**` runs the **build** workflow on `windows-2022`: it builds the Release x64 DLL with
the project's unchanged `build.bat` (Visual Studio 2022), runs the C++ and Python tests and uploads the artifact
`EtsNowPlaying-<commit>` (DLL, example settings, docs, license, `BUILD-INFO.txt`, `SHA256SUMS.txt`), kept 90 days.
Other branches can be built by hand: Actions → build → Run workflow, with a branch, tag or commit.

Test exactly that DLL in the game. Note its SHA-256 (from `SHA256SUMS.txt`).

## Publishing a release

Nothing is built for a release: the release workflow publishes the artifact that was tested.

1. Create an annotated tag on the tested commit. Its message is the release text; it must contain one line with the
   hash of the tested DLL:

   ```text
   git tag -a v1.1.5-gamepad.1 <commit> -F release-notes.txt
   ```

   ```text
   EtsNowPlaying 1.1.5-gamepad.1 (gamepad fork build)
   ...
   DLL SHA256: <64 hex digits>
   ```

2. `git push origin v1.1.5-gamepad.1`. Only tags matching `v*-gamepad.*` start the release workflow, and only in
   this repository; upstream tags never do.
3. The workflow finds the successful build of the tagged commit, downloads its artifact, checks `SHA256SUMS.txt` and
   that the DLL has the hash from the tag, and creates a **draft** release with all files.
4. Review the draft and publish it.

If the game test fails, fix it in a new commit, test the new artifact and tag that commit; never retag a published
version.

## Syncing with upstream

```text
git fetch upstream
git switch main && git merge --ff-only upstream/main
git switch gamepad && git merge main
```

`README.md` on `gamepad` is the fork's own. If a merge conflicts there, keep the fork's version and carry over
what matters for the fork by hand (for example a new setting or a changed install step). The other files usually
merge on their own.

## Pull requests to upstream

The `pr/*` branches start from upstream `main` and contain only what the original project needs (no fork version,
changelog, CI or portable build script).

After the first pull request is merged, the second branch is moved onto the new upstream `main` so that it only
contains what is not merged yet. This works the same for a merge commit and a squash merge:

```text
git fetch upstream
git rebase --onto upstream/main pr/gamepad-media-control pr/gamepad-source-switch
```

Then build and test it again and push it with `--force-with-lease` before opening the second pull request.
