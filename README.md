# csvpeek

`csvpeek` is a small command-line toolkit for inspecting and transforming CSV files. It is written in C++17 and uses only the standard library, so it builds with a single `cmake` invocation on most platforms.

## Features

- `view` - pretty-print a CSV as an aligned table.
- `columns` - list column names with their indices.
- `select` - keep only the selected columns (by name or index).
- `filter` - keep rows matching a condition (`eq`, `ne`, `contains`, `gt`, `lt`, `gte`, `lte`).
- `sort` - sort rows by a column, optionally numeric or descending.
- `stats` - count, distinct values, and numeric min/max/sum/mean for a column.
- `tojson` - convert a CSV to a JSON array of objects.

The CSV parser supports quoted fields, embedded commas and newlines, and escaped quotes (`""`).

## Build

```sh
cmake -S . -B build
cmake --build build
```

The binary is `build/csvpeek`. Tests are built as `build/csvpeek_tests`.

## Run tests

```sh
ctest --test-dir build
```

## Usage examples

```sh
# Pretty view
csvpeek view data.csv

# Select columns by name
csvpeek select data.csv -c name,age

# Filter rows where age > 30
csvpeek filter data.csv -c age gt 30
# (or with flags)
csvpeek filter data.csv -c age -o gt -v 30

# Sort numerically descending
csvpeek sort data.csv -c score --numeric --desc

# Column statistics
csvpeek stats data.csv -c score

# Convert to JSON
csvpeek tojson data.csv > data.json

# Custom delimiter
csvpeek view data.tsv --delim $'\t'
```

## Notes

- The first row of the input is treated as the header row.
- Columns can be referenced by name or by zero-based index.
- Numeric comparisons are used automatically when both values parse as numbers.
