# Full builds

The 29 full clean builds of the refactoring run, from `scores.json`. The compiler's output of each and its
parsed summary are not part of the published record (`refactor/README.md`, "Withheld"); this table is what they said.

| time | commit | after | warnings | errors | seconds |
| --- | --- | --- | ---: | ---: | ---: |
| 2026-09-24T17:35:41 | `6c01918` | level01 info pass baseline | 923 | 0 | 104 |
| 2026-09-24T22:28:54 | `26c8878` | after hcConstants | 923 | 0 | 102 |
| 2026-09-25T01:56:57 | `6dd4469` | after hcTime | 923 | 0 | 88 |
| 2026-09-25T02:15:02 | `9a03e72` | after the using-namespace-std sweep | 923 | 0 | 75 |
| 2026-09-25T12:46:16 | `f0147de` | after hcTools | 921 | 0 | 98 |
| 2026-09-25T14:59:38 | `a4714dd` | after hcSet | 995 | 0 | 104 |
| 2026-09-25T15:04:30 | `a4714dd` | after hcSet, overrides fixed | 921 | 0 | 102 |
| 2026-09-25T15:18:27 | `02d927e` | after hcSortedList | 921 | 0 | 102 |
| 2026-09-25T16:26:20 | `0a2c7e9` | after negotiator (bugs and dead code) | 920 | 0 | 104 |
| 2026-09-25T19:49:57 | `150dac5` |  | 918 | 0 | 88 |
| 2026-09-25T19:54:57 | `150dac5` |  | 917 | 0 | 93 |
| 2026-09-25T21:19:02 | `983db42` |  | 917 | 0 | 77 |
| 2026-09-25T21:25:18 | `983db42` |  | 917 | 0 | 79 |
| 2026-09-25T23:10:22 | `5852e98` |  | 916 | 0 | 96 |
| 2026-09-26T15:47:42 | `e877e7f` | after hcCraftingRecipe | 894 | 0 | 93 |
| 2026-09-26T17:30:03 | `0c06f78` | after hcVec | 902 | 0 | 77 |
| 2026-09-26T20:30:52 | `f4a0ede` | after the macro pass and hcMatrix | 902 | 0 | 80 |
| 2026-09-26T20:32:50 | `f4a0ede` | after the macro pass and hcMatrix | 902 + 67 nvcc | 0 | 70 |
| 2026-09-26T23:52:59 | `bc6dd8c` | after hcPlane and hcLine | 900 + 10 nvcc | 0 | 76 |
| 2026-09-27T11:44:07 | `845d260` |  | 901 + 10 nvcc | 0 | 91 |
| 2026-09-27T11:47:20 | `e0078ab` |  | 896 + 10 nvcc | 0 | 95 |
| 2026-09-27T15:55:18 | `a978313` | menu control | 900 + 10 nvcc | 0 | 98 |
| 2026-09-27T20:56:18 | `37fb130` |  | 836 + 10 nvcc | 0 | 94 |
| 2026-09-27T22:58:25 | `22452f7` |  | 830 + 10 nvcc | 0 | 364 |
| 2026-09-28T15:50:29 | `040b611` |  | 816 + 10 nvcc | 0 | 102 |
| 2026-09-29T00:52:48 | `9efee2d` | after engine/hcDFragmentND | 356 + 10 nvcc | 0 | 73 |
| 2026-10-02T22:28:19 | `659c9f8` | after level 9 | 196 + 10 nvcc | 0 | 106 |
| 2026-10-12T13:30:40 | `bf4a79e` | after the map (level 15) | 17 | 0 | 87 |
| 2026-10-12T21:59:07 | `1bafc3b` | the run's end | 17 | 0 | 182 |
