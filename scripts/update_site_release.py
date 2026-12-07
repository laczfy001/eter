#!/usr/bin/env python3
"""A weboldal kiadás-fájlja (site/latest.json): a program ezt kérdezi le az eter.co.hu-ról a frissítés kereséséhez.
Minden kiadáskor futtatni (a verzió a CMakeLists.txt-ből, a leírás a CHANGELOG.md legfelső szakaszából):
    python3 scripts/update_site_release.py [--prerelease]
A fájl alakja a GitHub „release” objektuma, így a program ugyanazzal a kóddal olvassa, mint a GitHub válaszát."""
import json, re, sys, datetime, pathlib
root = pathlib.Path(__file__).resolve().parent.parent
ver = re.search(r"project\(eter VERSION (\d+\.\d+\.\d+)", (root / "CMakeLists.txt").read_text()).group(1)
log = (root / "CHANGELOG.md").read_text()
m = re.search(r"^## " + re.escape(ver) + r"\s*\n(.*?)(?=^## |\Z)", log, re.S | re.M)
notes = m.group(1).strip() if m else ""
out = {
    "tag_name": "v" + ver,
    "name": "Éter " + ver,
    "prerelease": "--prerelease" in sys.argv,
    "draft": False,
    "published_at": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
    "html_url": "https://github.com/laczfy001/eter/releases/tag/v" + ver,
    "body": notes,
    "assets": [],
}
(root / "site" / "latest.json").write_text(json.dumps(out, indent=1, ensure_ascii=False) + "\n")
print("site/latest.json:", ver)
