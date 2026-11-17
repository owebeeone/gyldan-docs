"""Validate the built site, including local links, fragments and search output."""
from __future__ import annotations

import argparse
from html.parser import HTMLParser
import json
from pathlib import Path
from urllib.parse import unquote, urlsplit


class Page(HTMLParser):
    def __init__(self, text):
        super().__init__(convert_charrefs=True)
        self.ids = set()
        self.links = []
        self.feed(text)

    def handle_starttag(self, tag, attributes):
        attrs = dict(attributes)
        if attrs.get("id"):
            self.ids.add(attrs["id"])
        if tag == "a" and attrs.get("name"):
            self.ids.add(attrs["name"])
        for name in ("href", "src"):
            if attrs.get(name):
                self.links.append(attrs[name])


def check(site: Path, base_path="/gyldan-docs/") -> tuple[int, int]:
    site = site.resolve()
    pages = {path.resolve(): Page(path.read_text(encoding="utf-8")) for path in site.rglob("*.html")}
    if not pages or site / "index.html" not in pages:
        raise ValueError("site contains no home page")
    errors = []
    count = 0
    for filename, page in pages.items():
        for link in page.links:
            parsed = urlsplit(link)
            if parsed.scheme or parsed.netloc:
                continue
            raw = unquote(parsed.path)
            if raw.startswith(base_path):
                target = site / raw[len(base_path):]
            elif raw.startswith("/"):
                target = site / raw.lstrip("/")
            else:
                target = filename.parent / raw if raw else filename
            target = target.resolve()
            if target.is_dir():
                target = target / "index.html"
            count += 1
            if not target.is_relative_to(site) or not target.is_file():
                errors.append(f"{filename.relative_to(site)}: missing local link {link}")
            elif parsed.fragment and target in pages and unquote(parsed.fragment) not in pages[target].ids:
                errors.append(f"{filename.relative_to(site)}: missing anchor {link}")
    search = site / "search/search_index.json"
    if not search.exists() or not json.loads(search.read_text(encoding="utf-8")).get("docs"):
        errors.append("missing or empty search index")
    if errors:
        raise ValueError("\n".join(errors))
    return len(pages), count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("site", type=Path, nargs="?", default=Path(__file__).resolve().parents[1] / "site")
    args = parser.parse_args()
    pages, links = check(args.site)
    print(f"Verified {pages} HTML pages, {links} local references and the search index.")


if __name__ == "__main__":
    main()
