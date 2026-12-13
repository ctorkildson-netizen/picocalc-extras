#!/usr/bin/env python3
"""Open a pull request for each submodule that has a newer release tag.

Run from the top of a repository, in GitHub Actions (it needs git and gh,
and GH_TOKEN). Each submodule is pinned to a release tag; this looks up the
newest tag of the same kind (v1.3 -> v1.4, libssh2-1.11.1 -> libssh2-1.11.2,
no -rc or -beta), and for each upstream with a newer one, pushes a branch
"submodule/<name>-<tag>" that moves every path using it, opens a pull
request, and starts the build workflow on that branch as its check.

A submodule pinned to a commit that isn't a tag is left alone and listed in
the summary. A branch that already exists means its pull request is already
open (or was closed on purpose), so it isn't made again.

Usage: submodule-tags.py BUILD_WORKFLOW   (e.g. build.yml; "-" for none)
With DRY_RUN=1 in the environment it only says what it would do.
"""
import os
import re
import subprocess
import sys

NUM = r"\d+(?:\.\d+)*"


def run(*args, check=True):
    return subprocess.run(args, check=check, capture_output=True, text=True).stdout


def version(tag, prefix):
    return tuple(int(n) for n in tag[len(prefix):].split("."))


def remote_tags(url):
    """{tag: commit}, with annotated tags resolved to their commit."""
    tags = {}
    for line in run("git", "ls-remote", "--tags", url).splitlines():
        sha, ref = line.split("\t")
        name = ref[len("refs/tags/"):]
        if name.endswith("^{}"):
            tags[name[:-3]] = sha          # the commit wins over the tag object
        else:
            tags.setdefault(name, sha)
    return tags


def norm(url):
    return re.sub(r"(\.git)?/?$", "", url)


def summary(text):
    print(text)
    path = os.environ.get("GITHUB_STEP_SUMMARY")
    if path:
        with open(path, "a") as f:
            f.write(text + "\n")


def main():
    build = sys.argv[1] if len(sys.argv) > 1 else "-"
    repo = os.environ["GITHUB_REPOSITORY"]
    base = run("git", "rev-parse", "--abbrev-ref", "HEAD").strip()

    paths = {}
    for line in run("git", "config", "-f", ".gitmodules", "--get-regexp",
                    r"^submodule\..*\.path$", check=False).splitlines():
        key, path = line.split(" ", 1)
        url = run("git", "config", "-f", ".gitmodules",
                  key[:-len(".path")] + ".url").strip()
        paths[path] = url

    cache, moves, untagged = {}, {}, []
    for path, url in sorted(paths.items()):
        sha = run("git", "ls-tree", "HEAD", path).split()[2]
        tags = cache.setdefault(norm(url), remote_tags(url))
        current = [t for t, c in tags.items() if c == sha and re.search(NUM + "$", t)]
        if not current:
            untagged.append(f"{path} ({sha[:7]})")
            continue
        prefix = re.match(r"^(.*?)" + NUM + "$", current[0]).group(1)
        same_kind = [t for t in tags if re.fullmatch(re.escape(prefix) + NUM, t)]
        cur = max((t for t in current if t in same_kind), key=lambda t: version(t, prefix))
        new = max(same_kind, key=lambda t: version(t, prefix))
        if version(new, prefix) > version(cur, prefix):
            moves.setdefault((norm(url), new), []).append((path, cur, tags[new]))

    if not moves:
        summary("Every tagged submodule is on its newest release.")
    if os.environ.get("DRY_RUN"):
        for (url, new), items in sorted(moves.items()):
            summary(f"- would move {url} to {new}: " + ", ".join(f"{p} ({o})" for p, o, _ in items))
        moves = {}
    for (url, new), items in sorted(moves.items()):
        name = url.rsplit("/", 1)[-1]
        branch = f"submodule/{name}-{new}"
        if run("git", "ls-remote", "--heads", "origin", branch).strip():
            summary(f"- {name} {new}: branch {branch} already exists, skipped")
            continue
        run("git", "checkout", "-q", "-B", branch, base)
        for path, _, commit in items:
            run("git", "update-index", "--cacheinfo", f"160000,{commit},{path}")
        title = f"Move {name} to {new}"
        lines = [f"- `{p}`: {old} -> {new}" for p, old, _ in items]
        notes = f"{url}/releases/tag/{new}" if "github.com" in url else url
        run("git", "commit", "-q", "-m", title + "\n\n" + "\n".join(lines))
        run("git", "push", "-q", "origin", branch)
        body = (f"{name} has a new release, {new}: {notes}\n\n" + "\n".join(lines)
                + "\n\nOpened by the Submodule releases workflow.")
        made = subprocess.run(["gh", "pr", "create", "--base", base, "--head", branch,
                               "--title", title, "--body", body],
                              capture_output=True, text=True)
        if made.returncode == 0:
            summary(f"- {name} {new}: {made.stdout.strip()}")
        else:
            # Pull requests from Actions are switched off in this repository's
            # settings: say so in an issue instead, with the link to make one.
            link = f"https://github.com/{repo}/compare/{base}...{branch}?expand=1"
            out = run("gh", "issue", "create", "--title", title, "--body",
                      body + f"\n\nMake the pull request: {link}\n\n(Actions may not "
                      "open pull requests here: Settings > Actions > General > "
                      "Allow GitHub Actions to create and approve pull requests.)")
            summary(f"- {name} {new}: {out.strip()} (issue: pull requests from Actions are off)")
        if build != "-":
            subprocess.run(["gh", "workflow", "run", build, "--ref", branch])
        run("git", "checkout", "-q", base)

    if untagged:
        summary("\nNot on a release tag, so not watched: " + ", ".join(untagged))


if __name__ == "__main__":
    main()
