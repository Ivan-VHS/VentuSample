#!/usr/bin/env python3
"""Compatibility entry point; SVG enforcement is strictly read-only."""
from check_svg_size_floor import main

if __name__ == "__main__":
    raise SystemExit(main())
