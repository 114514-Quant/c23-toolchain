"""Build the Pages site or the documentation in the Linux package."""
import argparse
import html
import os
from pathlib import Path
import re
import shutil
import subprocess

DOC = Path("doc")
ZH = DOC / "zh_CN"
REPO = "https://github.com/114514-Quant/c23-toolchain"
HAN = re.compile(r"[\u3400-\u9fff]")


def check(condition, message):
    if not condition:
        raise SystemExit(message)


def names(folder, suffix):
    return {path.name for path in folder.glob("*" + suffix) if path.is_file()}


def nodes(path):
    text = path.read_text(encoding="utf-8")
    return [n.strip() for n in re.findall(r"^@node[ \t]+([^,\n]+)", text, re.M)]


def check_sources():
    english = names(DOC, ".texi") | names(DOC, ".1")
    required = {"c23.texi", "quickstart.texi", "c23cc.1", "c23ar.1"}
    check(required <= english, f"Missing English sources: {sorted(required - english)}")
    if not (ZH / "c23.texi").is_file():
        print("Chinese translation in progress. Building English documentation.")
        return False
    chinese = names(ZH, ".texi") | names(ZH, ".1")
    check(chinese == english, f"Missing Chinese sources: {sorted(english - chinese)}. "
          f"Unmatched Chinese sources: {sorted(chinese - english)}")
    master = (ZH / "c23.texi").read_text(encoding="utf-8")
    for setting in ("documentlanguage zh_CN", "documentencoding UTF-8"):
        check(re.search("^@" + setting.replace(" ", r"[ \t]+") + r"[ \t]*$", master, re.M | re.I),
              f"Expected @{setting} in {ZH}/c23.texi")
    for name in sorted(names(DOC, ".texi")):
        check(sorted(nodes(DOC / name)) == sorted(nodes(ZH / name)),
              f"Texinfo node names differ in {name}")
    return True


def build(src, dest, site):
    dest.mkdir(parents=True, exist_ok=True)
    info = dest / ("c23.zh_CN.info" if src == ZH else "c23.info")
    cmd = ["makeinfo", "--html" if site else "--no-split", "-o",
           str(dest if site else info), str(src / "c23.texi")]
    result = subprocess.run(cmd, stderr=subprocess.PIPE, text=True)
    check(result.returncode == 0 and not result.stderr.strip(),
          f"Check {src}/c23.texi ({cmd[1]}):\n{result.stderr}")
    if site:
        for page in ("index.html", "Getting-Started.html", "Standards.html"):
            path = dest / page
            check(path.is_file() and path.stat().st_size, f"Missing {path}")
            if src == ZH:
                check(HAN.search(html.unescape(path.read_text(encoding="utf-8"))),
                      f"Missing Chinese text in {path}")
    else:
        check(info.is_file() and info.stat().st_size, f"Missing {info}")


def man_pages(src, dest, site):
    dest.mkdir(parents=True, exist_ok=True)
    for path in sorted(src.glob("*.1")):
        if site:
            output = subprocess.check_output(["mandoc", "-Kutf-8", "-Thtml", str(path)])
            text = html.unescape(output.decode("utf-8"))
            check("<body" in text and (src != ZH or HAN.search(text)),
                  f"Check man page rendering for {path}")
            (dest / (path.name + ".html")).write_bytes(output)
        else:
            shutil.copyfile(path, dest / path.name)


def add_switch(page, href, label, lang):
    text = page.read_text(encoding="utf-8")
    if re.search(r'http-equiv=["\']?refresh', text, re.I):
        return
    link = (f'<p class="manual-language"><a href="{html.escape(href, quote=True)}" '
            f'hreflang="{lang}" lang="{lang}">{label}</a></p>')
    text, count = re.subn(r"<body\b[^>]*>", lambda m: m[0] + "\n" + link, text, count=1, flags=re.I)
    check(count == 1, f"Missing body in {page}")
    page.write_text(text, encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument("--site", type=Path)
    target.add_argument("--share", type=Path)
    args = parser.parse_args()
    zh = check_sources()
    if args.site:
        root = args.site
        build(DOC, root, True)
        man_pages(DOC, root / "man", True)
        if zh:
            translated = root / "zh_CN"
            build(ZH, translated, True)
            man_pages(ZH, translated / "man", True)
            for en_dir, zh_dir in ((root, translated), (root / "man", translated / "man")):
                for folder, other, label, lang in ((en_dir, zh_dir, "简体中文", "zh-CN"),
                                                   (zh_dir, en_dir, "English", "en")):
                    for page in folder.glob("*.html"):
                        peer = other / page.name
                        if not peer.is_file():
                            peer = other / "index.html"
                        check(peer.is_file(), f"No translation for {page}")
                        add_switch(page, os.path.relpath(peer, folder), label, lang)
        elif (ZH / "quickstart.texi").is_file():
            add_switch(root / "index.html", REPO + "/tree/main/doc/zh_CN", "中文译稿（GitHub）", "zh-CN")
            add_switch(root / "Getting-Started.html", REPO + "/blob/main/doc/zh_CN/quickstart.texi",
                       "中文快速入门源码（GitHub）", "zh-CN")
        (root / ".nojekyll").touch()
    else:
        build(DOC, args.share / "info", False)
        man_pages(DOC, args.share / "man/man1", False)
        if zh:
            build(ZH, args.share / "info", False)
            man_pages(ZH, args.share / "man/zh_CN/man1", False)


if __name__ == "__main__":
    main()
