#!/usr/bin/env python3
"""Fetch only the Wikipedia pages needed by our 60 FEVER claims.
Creates a minimal wiki-pages.zip so `resolve` can attach evidence text.
"""
import json, os, zipfile, io, urllib.request, urllib.parse, re, time

PAGES = [
    "Act_of_Violence", "Birthday_Song_-LRB-2_Chainz_song-RRB-", "Blue_Jasmine", "Bullitt",
    "Chechen-Ingush_Autonomous_Soviet_Socialist_Republic", "Civilization_IV", "Danny_Brown",
    "Dead_Man_Walking_-LRB-film-RRB-", "Finding_Dory", "First_inauguration_of_Bill_Clinton",
    "Francis_I_of_France", "French_Indochina", "Global_warming", "Greek_language",
    "Ingushetia", "Janet_Leigh", "Jay_Mohr", "Jewell_-LRB-singer-RRB-", "John_Frusciante",
    "Leonard_Nimoy", "Liam_Neeson", "Love_the_Way_You_Lie", "Magic_Johnson",
    "Mahira_Khan", "Mani_Ratnam", "Mary-Kate_and_Ashley_Olsen", "Meteora_-LRB-album-RRB-",
    "Microbiologist", "Moonlight_-LRB-2016_film-RRB-", "Mount_Rushmore", "Mystic_River_-LRB-film-RRB-",
    "New_York_Knicks", "Poldark_-LRB-2015_TV_series-RRB-", "Princess_Mononoke",
    "Professional_wrestling", "Raees_-LRB-film-RRB-", "Renato_Balestra", "Ripon_College_-LRB-Wisconsin-RRB-",
    "San_Diego_Comic-Con", "Sean_Penn", "Shane_McMahon", "Sleipnir", "Stadium_Arcadium",
    "Steve_Ditko", "Sweet_and_Lowdown", "Taps_-LRB-film-RRB-",
    "The_Adventures_of_Pluto_Nash", "The_Sugarland_Express", "Topman", "Vietnam",
    "Winter's_Tale_-LRB-novel-RRB-",
]

FEVER_DIR = os.path.join("evals", "truth", "fever")
WIKI_ZIP = os.path.join(FEVER_DIR, "wiki-pages.zip")

def fetch_page(title):
    url = ("https://en.wikipedia.org/w/api.php"
           "?action=query&prop=extracts&explaintext=1&format=json"
           "&titles=" + urllib.parse.quote(title))
    req = urllib.request.Request(url, headers={"User-Agent": "TruthEngine/1.0 (contact: truthengine@example.com)"})
    with urllib.request.urlopen(req, timeout=30) as resp:
        data = json.loads(resp.read().decode("utf-8"))
    pages = data["query"]["pages"]
    for pid, pdata in pages.items():
        return pdata.get("extract", ""), pid
    return "", ""

def split_sentences(text):
    parts = re.split(r'(?<=[.!?])\s+', text.strip())
    return [p.strip() for p in parts if p.strip()]

os.makedirs(FEVER_DIR, exist_ok=True)

mode = "a" if os.path.exists(WIKI_ZIP) else "w"
with zipfile.ZipFile(WIKI_ZIP, mode, zipfile.ZIP_DEFLATED) as zf:
    existing = set(zf.namelist()) if mode == "a" else set()
    for i, title in enumerate(PAGES):
        fname = f"{title}.jsonl"
        if fname in existing:
            print(f"[{i+1}/{len(PAGES)}] {title} (skipped, already have)")
            continue
        for attempt in range(3):
            try:
                print(f"[{i+1}/{len(PAGES)}] {title} (attempt {attempt+1})")
                extract, pid = fetch_page(title)
                break
            except Exception as e:
                print(f"  error: {e}, waiting 10s...")
                time.sleep(10)
        else:
            print(f"  FAILED after 3 attempts, skipping")
            continue
        sentences = split_sentences(extract)
        lines = "\n".join(f"{j}\t{s}" for j, s in enumerate(sentences))
        obj = {"id": title, "lines": lines}
        content = json.dumps(obj, ensure_ascii=False)
        zf.writestr(fname, content)
        time.sleep(0.3)  # be polite to Wikipedia

print(f"Done. {WIKI_ZIP} ({os.path.getsize(WIKI_ZIP):,} bytes)")