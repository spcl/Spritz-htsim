import argparse

# ...existing code...

parser = argparse.ArgumentParser(  # or reuse the existing parser
    # ...existing code...
)

# ...existing code with other parser.add_argument(...) calls...

parser.add_argument(
    "--sf-topo",
    dest="sf_topo",
    type=str,
    default=None,
    help="Slim Fly topology spec (e.g., p7q9). Parsed only; does not change behavior."
)

# ...existing code...

args = parser.parse_args()

# ...existing code...