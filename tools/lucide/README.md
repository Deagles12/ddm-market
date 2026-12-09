# DDM Market: Lucide interface icons

Source: [Lucide](https://github.com/lucide-icons/lucide/tree/c7977adf07596b573bb01ff83e9c29501d1e341b/icons), pinned to c7977adf07596b573bb01ff83e9c29501d1e341b.
The 41 SVGs in svg/ are unmodified upstream files with round 2-unit strokes on their original 24-unit grid. manifest.json maps game slot IDs to original artwork and SHA-256 hashes. ISC and the additional MIT notice for Feather-derived icons are preserved verbatim in LICENSE.txt. A copy also travels in the runtime widget style sheet.

PNG outputs in png/128 and png/256: transparent straight alpha, primary ink #E8EAED, optical centering with a bounded translation, no individual stroke rescaling. GUI atlas glyphs use white RGB and the same antialiased masks so native widget colors can be applied without double-darkening the glyph.

On a Python 3.10+ environment, install the optional authoring dependencies from requirements.txt and run python tools/build_icons.py --render-sources. Ordinary atlas regeneration from the committed 256px PNGs only needs Pillow: python tools/build_icons.py. Neither build step downloads files. The source PNGs and SVGs are not included in the PBO. Two native lossless BGRA8 atlases total 1.25 MiB and use DayZ's mpix 1 / mpix 2 image-set scheme. The palette is defined in PALETTE in the builder. Use DDMBackdrop only for the base canvas and DDMPanel for surfaces.
