#!/usr/bin/env python3
"""Emit password vectors from the Python implementation for test_pwd's cross-check mode.

The C firmware code and the host tool implement the same algorithm independently; this
feeds a few hundred deterministic pseudo-random heads (UID + MFG in the real DDMMYY NNL
shape) through soniclear.gen_pwd so `make test` fails if the two ever diverge.
Usage: python3 test/cross_check.py | ./test/test_pwd -
"""
import os
import random
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from soniclear import gen_pwd  # noqa: E402

rng = random.Random(0x5EED)
for _ in range(500):
    uid = [0x04] + [rng.randrange(256) for _ in range(6)]
    mfg = "%02d%02d%02d %02d%s" % (
        rng.randint(1, 28), rng.randint(1, 12), rng.randint(18, 30),
        rng.randint(0, 99), chr(rng.randint(ord("A"), ord("Z"))))
    print("%s\t%s\t%s" % ("".join("%02X" % b for b in uid), mfg, gen_pwd(uid, list(mfg.encode()))))
