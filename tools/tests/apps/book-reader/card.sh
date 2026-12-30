#!/bin/bash
set -e
mkdir -p "$1/books"; python3 "$(dirname "$0")/make_books.py" "$1/books"
