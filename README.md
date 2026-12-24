# histplt

a small c library that prints a text histogram to the terminal using [unicode block characters](https://en.wikipedia.org/wiki/Block_Elements). each column is one bucket, and bar height is scaled to the largest bucket.

- plain c99, no dependencies beyond the c standard library and `libm`
- auto-ranges the input: bucket edges are computed from the data's min and max
- eight-level vertical resolution per row using unicode block elements
- configurable width (`cols`) and height (`rows`) in terminal cells

## build

```sh
make          # build bin/main
make run      # build and run
make clean    # remove obj/ and bin/
```

the build uses `cc -Wall -Wextra -MMD`. the link step links against `libm` (`-lm`) because the demo calls `sqrtf`.

## usage

include the header and pass a float array:

```c
#include "plt/plt.h"

float data[N];
/* fill data[] */
plt_hist(data, N, 12, 40);   /* 12 rows, 40 columns */
```

| parameter | description |
|-----------|-------------|
| `data`    | pointer to `len` float samples |
| `len`     | number of samples |
| `rows`    | histogram height in terminal rows |
| `cols`    | number of buckets (one per column) |

the function prints the observed range (`x range: [min max]`) and then the histogram.

## how it works

### binning

each sample is assigned to a bucket:

```
bucket = ((x - x_min) / (x_max - x_min)) * cols
bucket = min(bucket, cols - 1)          /* clamp */
buckets[bucket]++
```

with `x_min = 0`, `x_max = 1`, and `cols = 5`, each bucket is 0.2 wide:

```
x:      0.0       0.2       0.4       0.6       0.8       1.0
        |---------|---------|---------|---------|---------|
bucket:     0         1         2         3         4
                      ^ 0.37 → 0.37 × 5 = 1.85 → bucket 1
                                ^ 0.5 → 2.5 → bucket 2
                                                        ^ 1.0 → 5 → clamp → 4
```

the clamp is required. the maximum value maps to exactly `cols`, which is outside the array. without it the program writes past the end of `buckets[]`.

`buckets_max` tracks the largest count and is used in the next step.

### scaling

each count is converted to a height in units of 1/8 of a row. One row is 8 units, so the full histogram height is `rows * 8`:

```
buckets[i] = buckets[i] * rows * 8 / buckets_max
```

with `rows = 3`, the tallest bucket reaches 24 units. the example below uses these scaled values:

```
        C0    C1    C2    C3    C4
value:  20     6    24    10     3

 24 +-----+-----+-----+-----+-----+
    |     |     |  ██ |     |     |
 16 +-----+-----+-----+-----+-----+   R0 (base 16)
    |  ▄  |     |  ██ |     |     |
  8 +-----+-----+-----+-----+-----+   R1 (base 8)
    |  ██ |     |  ██ |  ▂  |     |
  0 +-----+-----+-----+-----+-----+   R2 (base 0)
    |  ██ |  ▆  |  ██ |  ██ |  ▃  |
    +-----+-----+-----+-----+-----+
```

### rendering

rows are drawn top to bottom. for each row `i`, the base height is `(rows - 1 - i) * 8`. for each column:

```
level = buckets[j] - base
level = clamp(level, 0, 8)
print blocks[level]
```

`blocks[0]` is a space and `blocks[8]` is the full block `█`. the result for the example above:

| | c0 (20) | c1 (6) | c2 (24) | c3 (10) | c4 (3) |
|---|---|---|---|---|---|
| R0 (base 16) | `▄` (4) | ` ` (−10 → 0) | `█` (8) | ` ` (0) | ` ` (0) |
| R1 (base 8)  | `█` (8) | ` ` (0)       | `█` (8) | `▂` (2) | ` ` (0) |
| R2 (base 0)  | `█` (8) | `▆` (6)       | `█` (8) | `█` (8) | `▃` (3) |

each bar is clamped at both ends. levels below 0 leave the row empty and levels above 8 fill it. a bar of height 24 therefore fills all three rows, and a bar of height 6 fills only the bottom row, partially.

## limitations

- if `x_max == x_min`, the bucket index divides by zero. constant input is not handled yet.
- non-finite values (`NaN`, `±INF`) are not filtered and will corrupt the range.
- output width is fixed by `cols`; the library does not query the terminal size.
- requires a utf-8 locale and a font with block elements. otherwise the bars show as `?` or boxes.
- heights are quantized to 1/8 of a row, so very small counts may round down to an empty cell.
