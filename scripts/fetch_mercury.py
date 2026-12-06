#!/usr/bin/env python3
"""Prepare USGS MESSENGER enhanced-color mosaic from its documented public-domain JPEG derivative."""
import argparse, hashlib, io, json, urllib.request
from pathlib import Path
from PIL import Image
URL="https://upload.wikimedia.org/wikipedia/commons/4/41/Mercury_MESSENGER_MDIS_Basemap_EnhancedColor_Mosaic_Global_32ppd.jpg"
SOURCE="https://astrogeology.usgs.gov/search/map/mercury_messenger_mdis_basemap_enhanced_color_global_mosaic_665m"
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--output",type=Path,required=True)
    args=p.parse_args()
    req=urllib.request.Request(URL,headers={"User-Agent":"CelestialAtlas/0.9.0 (scientific visualization; github.com/ZJY-HSBL/Celestial-Atlas)"})
    with urllib.request.urlopen(req,timeout=120) as response:
        raw=response.read(50*1024*1024+1)
    if len(raw)>50*1024*1024 or not raw.startswith(b"\xff\xd8\xff"):
        raise RuntimeError("Unexpected source content")
    with Image.open(io.BytesIO(raw)) as im:
        if im.size!=(11520,5760):raise RuntimeError(f"Unexpected source dimensions {im.size}")
        out=im.convert("RGB").resize((4096,2048),Image.Resampling.LANCZOS)
        args.output.parent.mkdir(parents=True,exist_ok=True)
        tmp=args.output.with_suffix(".tmp")
        out.save(tmp,format="PNG")
        tmp.replace(args.output)
    metadata={"source":SOURCE,"download":URL,"credit":"USGS / Johns Hopkins APL / Applied Coherent Technology; NASA MESSENGER MDIS","kind":"enhanced color, not natural visual color","projection":"simple cylindrical; east-positive -180 to 180","source_sha256":hashlib.sha256(raw).hexdigest(),"sha256":hashlib.sha256(args.output.read_bytes()).hexdigest(),"dimensions":[4096,2048]}
    args.output.with_suffix(".provenance.json").write_text(json.dumps(metadata,indent=2),encoding="utf-8")
if __name__=="__main__":main()
