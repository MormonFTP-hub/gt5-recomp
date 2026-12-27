#!/usr/bin/env python3
"""Takes "paste this command" malware out of comments (.github/workflows/comment-guard.yml runs it).

Throwaway accounts answer problem reports with an invented "same problem here" and a disguised command that downloads a
program from another website and runs it. For a post by anyone who isn't part of the project this script
  1. replaces the command with a note (the rest of the text stays),
  2. hides the comment as spam,
  3. writes one warning below it, which also reaches those who got the comment by e-mail.
A command inside a quote ("> ...") is only taken out: people quote such comments to warn others.

What counts is in find(): a command that both downloads and runs, or one that hides what it does, or a download with
a password. Commands that only use this project's own main branch or releases are left alone.

    comment_guard.py event                the post GitHub started the workflow for (GITHUB_EVENT_PATH)
    comment_guard.py sweep [HOURS]        everything changed in the last HOURS (default 7)
    comment_guard.py comment ID [--force] one issue comment, --force: whoever wrote it (to try the script out)
    comment_guard.py test FILE...         only say what would be found in saved posts, one JSON object a line
"""
import datetime
import json
import os
import re
import sys
import unicodedata
import urllib.error
import urllib.request

REPO = os.environ.get("GITHUB_REPOSITORY", "MormonFTP-hub/gt5-recomp")
TRUSTED = {"OWNER", "MEMBER", "COLLABORATOR", "CONTRIBUTOR"}
NOTE = "[command removed: it would have downloaded and run a program from another website]"
MARK = "<!-- comment-guard %s -->"
WARNING = """**The comment by %s above was malware and has been hidden automatically.** It asked you to run something that \
downloads a program from another website. It isn't from this project. Please don't run it, also not from the e-mail GitHub \
may have sent you.

If you already did: disconnect the PC from the internet, scan it with Windows Security (**Microsoft Defender Offline \
scan**), and change your important passwords from another device.

Fixes for the port only come through **Updates** > **Update now** in the launcher, or from this repository's releases \
page. If this comment was hidden by mistake, say so below, without the command.
"""

# --- what is a trap ---

FETCH = r"\b(irm|iwr|invoke-restmethod|invoke-webrequest|curl|wget|start-bitstransfer|bitsadmin|downloadstring|downloadfile|" \
        r"downloaddata|openread|net\.webclient|xmlhttp|httpclient)\b|certutil\b.*urlcache"
RUN = r"\b(iex|invoke-expression|invoke-command|icm|start-process|saps|invoke-item|scriptblock)\b|" \
      r"\|\s*(sudo\s+)?(\w*/)*(ba|z|da|k)?sh\b|\|\s*(sudo\s+)?(python\d?|perl|node|cmd|powershell|pwsh)\b|" \
      r"\b(ba|z)?sh\s+(-c\s+[\"']?\$\(|<\()|\bcmd(\.exe)?\s*/[ck]\b|\b(powershell|pwsh)(\.exe)?\s+[-/]|" \
      r"&\s*\(|\bchmod\s+\+x|(^|[;&|]\s*)(start\s+)?[\"']?(\./|\.\\|%\w+%\\|\$env:\w+\\)[\w.\\/-]+"
ALONE = [
    r"\bmshta(\.exe)?\b.*(https?:|javascript:|vbscript:|\\\\)",
    r"\b(powershell|pwsh)(\.exe)?\b.*\s[-/]e(n|nc|nco\w*)?\s+[\"']?[a-z0-9+/=]{24,}",
    r"frombase64string",
    r"\b(regsvr32|rundll32|msiexec|wmic|cscript|wscript)(\.exe)?\b.*(https?:|javascript:|vbscript:)",
    r"\b(iex|invoke-expression)\b.*(\{\d\}.*-f\b|\[char\]|-join|-replace|\.replace\()",
]
OWN = re.compile(r"https://(github\.com/MormonFTP-hub/gt5-recomp/releases/|raw\.githubusercontent\.com/MormonFTP-hub/gt5-recomp/(main|v\d+\.\d+\.\d+)/)[\w./%-]*", re.I)
ADDRESS = re.compile(r"https?://[^\s\"'`)<>\]]+", re.I)
ARCHIVE = re.compile(r"https?://[^\s\"'`)<>\]]+?(\.(zip|rar|7z|exe|msi|scr)\b|(mediafire|gofile|mega|dropbox|anonfiles|sendspace)\.\w+/)", re.I)
PASSWORD = re.compile(r"\b(pass(word|wort)?|pw|пароль)\b\s*(is|:|=|-)\s*[\"'`*]*\w{3,}", re.I)


def plain(text):
    """The text as a shell would read it: no invisible characters, no escapes or joined quotes inside words."""
    text = unicodedata.normalize("NFKC", text)
    text = "".join(c for c in text if unicodedata.category(c) != "Cf")
    text = re.sub(r"(?<=\w)[`^](?=\w)", "", text)
    text = re.sub(r"(?<=\w)(''|\"\"|['\"]\s*\+\s*['\"])(?=\w)", "", text)
    return text


def is_trap(text):
    """True when one command (a line, or a block of code) downloads and runs, or hides what it does."""
    t = plain(text)
    flat = re.sub(r"\s+", " ", t)
    if any(re.search(p, flat, re.I) for p in ALONE):
        return True
    if not re.search(FETCH, t, re.I) or not re.search(RUN, t, re.I | re.M):
        return False
    addresses = ADDRESS.findall(t)
    if not addresses:                               # talk about such commands names no address; a trap may leave the https:// out
        return bool(re.search(r"(" + FETCH + r")[\s'\"(]+(-\w+\s+)*[\w-]+(\.[\w-]+)*\.[a-z]{2,}\b", t, re.I))
    return not all(OWN.fullmatch(a.rstrip(".,;")) for a in addresses)


def find(body):
    """Returns (text without its traps, how many were outside quotes, how many inside)."""
    body = body or ""
    lines, out, open_, quoted = body.replace("\r\n", "\n").split("\n"), [], 0, 0
    i = 0
    while i < len(lines):
        fence = re.match(r"^(\s*(?:>\s*)*)(`{3,}|~{3,})", lines[i])
        if fence:                                                   # a block of code, as one command
            j = i + 1
            while j < len(lines) and not re.match(r"^\s*(?:>\s*)*" + re.escape(fence[2]), lines[j]):
                j += 1
            block = lines[i:j + 1]
            inside = "\n".join(re.sub(r"^\s*(?:>\s*)+", "", x) for x in block[1:])
            if is_trap(inside):
                out.append(fence[1] + NOTE)
                quoted, open_ = quoted + (">" in fence[1]), open_ + (">" not in fence[1])
            else:
                out += block
            i = j + 1
            continue
        if is_trap(lines[i]):
            q = re.match(r"^\s*(?:>\s*)*", lines[i])[0]
            # the words before the first thing in `...` may stay
            before = lines[i][len(q):].split("`")[0] if lines[i].count("`") >= 2 else ""
            out.append(q + ((before if not is_trap(before) else "") + " " + NOTE).strip())
            quoted, open_ = quoted + (">" in q), open_ + (">" not in q)
        else:
            out.append(lines[i])
        i += 1
    # "download the fix, password: ...": the link and the password at most two lines apart, not in a log and not in a quote
    code, talk = False, []
    for x in out:
        code ^= bool(re.match(r"^\s*(`{3,}|~{3,})", x))
        talk.append("" if code or x.lstrip().startswith(">") else x)
    for i, x in enumerate(talk):
        if ARCHIVE.search(x) and PASSWORD.search(plain("\n".join(talk[max(0, i - 2):i + 3]))):
            out[i] = NOTE
            open_ += 1
    return "\n".join(out), open_, quoted

# --- GitHub ---


def call(method, url, data=None):
    req = urllib.request.Request(url if url.startswith("https:") else "https://api.github.com/" + url, method=method,
                                 data=None if data is None else json.dumps(data).encode(),
                                 headers={"Authorization": "Bearer " + os.environ["GH_TOKEN"], "Accept": "application/vnd.github+json",
                                          "User-Agent": "gt5-comment-guard", "Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=60) as r:
        raw = r.read()
    return json.loads(raw) if raw else None


def graphql(query, **variables):
    r = call("POST", "graphql", {"query": query, "variables": variables})
    if r.get("errors"):
        raise RuntimeError("; ".join(e.get("message", "?") for e in r["errors"]))
    return r["data"]


def act(post, force=False):
    """post: kind (comment, review, issue, pull, discussion, answer), id, node, who, assoc, body, number / thread, root."""
    if not force and post["assoc"] in TRUSTED:
        return True
    text, open_, quoted = find(post["body"])
    if not open_ and not quoted:
        return True
    kind, ok = post["kind"], True
    print("%s %s by %s: %d outside quotes, %d inside" % (kind, post["id"], post["who"], open_, quoted))

    def step(what, do):
        nonlocal ok
        try:
            do()
            print("  %s: done" % what)
        except (urllib.error.URLError, RuntimeError, KeyError, TypeError) as e:
            print("::error::%s %s: %s failed: %s" % (kind, post["id"], what, e))
            ok = False

    repo = "repos/%s/" % REPO
    edit = {
        "comment": lambda: call("PATCH", repo + "issues/comments/%s" % post["id"], {"body": text}),
        "review": lambda: call("PATCH", repo + "pulls/comments/%s" % post["id"], {"body": text}),
        "issue": lambda: call("PATCH", repo + "issues/%s" % post["id"], {"body": text}),
        "pull": lambda: call("PATCH", repo + "pulls/%s" % post["id"], {"body": text}),
        "discussion": lambda: graphql("mutation($i:ID!,$b:String!){updateDiscussion(input:{discussionId:$i,body:$b}){discussion{id}}}", i=post["node"], b=text),
        "answer": lambda: graphql("mutation($i:ID!,$b:String!){updateDiscussionComment(input:{commentId:$i,body:$b}){comment{id}}}", i=post["node"], b=text),
    }
    step("take the command out", edit[kind])
    if not open_:
        return ok
    if kind in ("comment", "review", "answer"):
        step("hide", lambda: graphql("mutation($i:ID!){minimizeComment(input:{subjectId:$i,classifier:SPAM}){minimizedComment{isMinimized}}}", i=post["node"]))
    mark = MARK % post["node"]
    body = WARNING % post["who"] + "\n" + mark
    if kind in ("discussion", "answer"):
        def warn():
            d = graphql("query($i:ID!){node(id:$i){... on Discussion{comments(last:100){nodes{body replies(last:100){nodes{body}}}}}}}", i=post["thread"])
            seen = [c["body"] for c in d["node"]["comments"]["nodes"]] + [x["body"] for c in d["node"]["comments"]["nodes"] for x in c["replies"]["nodes"]]
            if any(mark in b for b in seen):
                return
            graphql("mutation($d:ID!,$r:ID,$b:String!){addDiscussionComment(input:{discussionId:$d,replyToId:$r,body:$b}){comment{id}}}",
                    d=post["thread"], r=post.get("root"), b=body)
    else:
        def warn():
            for page in range(1, 20):
                got = call("GET", repo + "issues/%s/comments?per_page=100&page=%d" % (post["number"], page))
                if any(mark in (c["body"] or "") for c in got):
                    return
                if len(got) < 100:
                    break
            call("POST", repo + "issues/%s/comments" % post["number"], {"body": body})
    step("warn below it", warn)
    return ok


def comment_post(c):
    return dict(kind="comment", id=c["id"], node=c["node_id"], who=c["user"]["login"], assoc=c["author_association"], body=c["body"],
                number=c["issue_url"].rsplit("/", 1)[1])


def issue_post(i):
    return dict(kind="pull" if "pull_request" in i else "issue", id=i["number"], node=i["node_id"], who=i["user"]["login"],
                assoc=i["author_association"], body=i["body"], number=i["number"])


def from_event():
    with open(os.environ["GITHUB_EVENT_PATH"], encoding="utf-8") as f:
        e = json.load(f)
    if "discussion" in e:
        d = e["discussion"]
        if "comment" in e:
            c = e["comment"]
            root = None
            if c.get("parent_id"):                 # an answer to an answer: the warning goes to the same place
                root = graphql("query($i:ID!){node(id:$i){... on DiscussionComment{replyTo{id}}}}", i=c["node_id"])["node"]["replyTo"]["id"]
            return dict(kind="answer", id=c["id"], node=c["node_id"], who=c["user"]["login"], assoc=c["author_association"], body=c["body"],
                        thread=d["node_id"], root=root or c["node_id"])
        return dict(kind="discussion", id=d["number"], node=d["node_id"], who=d["user"]["login"], assoc=d["author_association"], body=d["body"],
                    thread=d["node_id"])
    return comment_post(e["comment"]) if "comment" in e else issue_post(e["issue"])


def sweep(hours):
    since = (datetime.datetime.now(datetime.timezone.utc) - datetime.timedelta(hours=hours)).strftime("%Y-%m-%dT%H:%M:%SZ")
    posts = []

    def pages(url):
        for page in range(1, 11):
            got = call("GET", "repos/%s/%s&since=%s&per_page=100&page=%d" % (REPO, url, since, page))
            yield from got
            if len(got) < 100:
                return
    posts += [comment_post(c) for c in pages("issues/comments?sort=updated&direction=desc")]
    posts += [issue_post(i) for i in pages("issues?state=all&sort=updated&direction=desc")]
    for c in pages("pulls/comments?sort=updated&direction=desc"):
        posts.append(dict(kind="review", id=c["id"], node=c["node_id"], who=c["user"]["login"], assoc=c["author_association"], body=c["body"],
                          number=c["pull_request_url"].rsplit("/", 1)[1]))
    owner, name = REPO.split("/")
    one = "id author{login} authorAssociation body updatedAt"
    d = graphql("query($o:String!,$n:String!){repository(owner:$o,name:$n){discussions(first:20,orderBy:{field:UPDATED_AT,direction:DESC}){nodes{number "
                + one + " comments(last:50){nodes{" + one + " replies(last:50){nodes{" + one + "}}}}}}}}", o=owner, n=name)

    def add(kind, x, **more):
        if x["updatedAt"] >= since:
            posts.append(dict(kind=kind, id=more.pop("id", x["id"]), node=x["id"], who=(x["author"] or {}).get("login", "ghost"),
                              assoc=x["authorAssociation"], body=x["body"], **more))
    for t in d["repository"]["discussions"]["nodes"]:
        add("discussion", t, id=t["number"], thread=t["id"])
        for c in t["comments"]["nodes"]:
            add("answer", c, thread=t["id"], root=c["id"])
            for r in c["replies"]["nodes"]:
                add("answer", r, thread=t["id"], root=c["id"])
    print("%d posts changed since %s" % (len(posts), since))
    return posts


def main(a):
    if a and a[0] == "test":
        n = hits = 0
        for path in a[1:]:
            with open(path, encoding="utf-8") as f:
                for line in f:
                    p = json.loads(line)
                    n += 1
                    text, o, q = find(p["body"])
                    if o or q:
                        hits += 1
                        print("%s by %s (%s): %d outside quotes, %d inside" % (p.get("id"), p.get("user"), p.get("assoc"), o, q))
        print("%d posts, %d with something found" % (n, hits))
        return 0
    if a and a[0] == "sweep":
        return 0 if all([act(p) for p in sweep(float(a[1]) if len(a) > 1 else 7)]) else 1
    if len(a) > 1 and a[0] == "comment":
        return 0 if act(comment_post(call("GET", "repos/%s/issues/comments/%d" % (REPO, int(a[1])))), "--force" in a) else 1
    if a == ["event"]:
        return 0 if act(from_event()) else 1
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
