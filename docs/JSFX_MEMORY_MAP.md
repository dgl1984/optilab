# OptiLab Core JSFX memory map (1.7 cleanup candidate)

Explicit EEL2 local-memory arrays use the following cell ranges. End addresses
in this document are exclusive. Scalar variables and instance fields are
separate from these explicit array addresses. This layout is a source-level
arithmetic check, not a runtime validation claim.

## Fixed arenas

| Base | Cells | Contents |
|---:|---:|---|
| 20000 | 2 | Independent GUI input and output peak holds, initialized to -60 dB |
| 59800 | 5 | Density crossover frequencies |
| 60000 | 270 | LR4 left |
| 60270 | 270 | LR4 right |
| 60540 | 540 | LR8 left |
| 61080 | 540 | LR8 right |
| 61620 | 12 | Two six-band scratch arrays |
| 1000000 | 8192 | Four final clip-follower rings of 2048 cells |
| 1008192 | 24576 | Twelve snubber rings of 2048 cells |
| 1040960 | 16384 | Two mastering lookahead rings of 8192 cells |
| 3000000 | 85 | Previous coordinator values |
| 4000000 | 78 | Phase allpass coefficients, history, frequencies, extra HP state |
| 4100000 | 16384 | Eight clip-follower rings of 2048 cells |
| 7000000 | 1152 | Nine endpoint tables of 128 cells (85 used per table) |
| 7001152 | 512 | Four 128-cell coordinator arrays (flags, values, clean, push) |
| 7100000 | 72 | Eight AGC split biquads of nine cells |
| 7200000 | <=35568 | Tonal UnifiedGainPlanner |
| 7300000 | <=35568 | Final UnifiedGainPlanner |

The LR4 stage `s` (0 through 4) has `4+s` biquads, totaling 30 per
channel. LR8 has `8+2*s`, totaling 60 per channel. The last stage starts
at offsets 198 and 396 respectively. Each biquad has nine cells, of which
four are history; the reset loop clears 720 history cells in 180 biquads
and 12 band scratch cells, preserving coefficients.

At 768 kHz, each planner uses `n = max(40, ceil(7.5 * rate/1000)) + 160 = 5920`,
`div1 = 32`, and `fast_n = ceil(0.0012 * rate/div1)+1 = 30`. Total is
`6*n + fast_n + 18 = 35568` cells; exclusive ends are 7235568 and 7335568.

## Rate-dependent arenas

The hybrid allocation starts at 100000. Set
`B = max(16384, floor(rate*0.060+0.5)+8)` and
`E = max(8192, floor(rate*0.040+0.5)+2)`.

| Offset from 100000 | Cells | Contents |
|---|---:|---|
| 0 | 7*B | raw L/R, burden, event gate, candidate L/R, makeup |
| 7*B | 2*E | Reference and delta energy rings |

Hybrid exclusive end H = `100000 + 7*B + 2*E`. Delivery starts at H+256.

| Offset from delivery base | Cells | Contents |
|---:|---:|---|
| 0 | 6144 | L/R delay and required gain, each 2048 |
| 6144 | 258 | Two 129-tap detector histories |
| 6402 | 2064 | 129 taps x 16 phases |
| 8722 | 18 | Sustained gain history (after 256-cell gap) |
| 8996 | 2048 | Gain anticipation shape (after 256-cell gap) |

At 768 kHz, B=46088 and E=30722. H=484060, delivery base=484316,
and delivery exclusive end=495360. The next fixed arena starts at 1000000.
At every supported lower rate the rate-dependent allocation is no larger.
No arena overlaps. Five obsolete hybrid rings are removed (5*B cells). The former mode compensation and diagnostic reference
rings (40960 cells total) are no longer used or cleared; remaining fixed
addresses have not moved.

The 256-cell gaps are reserved padding, not alignment to a 256-cell boundary.
