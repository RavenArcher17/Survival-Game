"""The register of outfits: sets.py and sets_lands.py and sets_town.py put their recipes in."""
SETS = {}


def outfit(f):
    SETS[f.__name__] = f; return f
