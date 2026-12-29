"""Compatibility entry point. The guide now reads the complete playable dex."""
import argparse
from gen_dex import main

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    main(parser.parse_args().check)
