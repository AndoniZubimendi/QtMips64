#!/usr/bin/env python3
import glob
import sys
import xml.etree.ElementTree as ET

failed = False
for path in sorted(glob.glob("translations/*.ts")):
    tree = ET.parse(path)
    for msg in tree.iter("message"):
        tr = msg.find("translation")
        if tr is not None and tr.get("type") == "unfinished":
            src = msg.findtext("source", "")
            print(f"UNFINISHED in {path}: {src}")
            failed = True
if failed:
    sys.exit(1)
print("All translations are complete.")
