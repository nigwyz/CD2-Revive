# -*- coding: utf-8 -*-
"""Convenience entry point for local/mock runs (the loader uploads troy/*.py module by module)."""
from __future__ import absolute_import

import troy.runtime as runtime


def main():
    return runtime.start()


if __name__ == '__main__':
    print(main())
