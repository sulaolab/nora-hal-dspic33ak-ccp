# NORA migration — where these sources come from (2026-08-09)

This repository used to be the place where the dsPIC33AK CCP Input Capture HAL
was edited. It is now a **published snapshot** of a tree that runs on silicon.
This document records what moved, and the evidence that the move was faithful.

## The chain

    dsp-sonora main, src/hal_ccp_input_capture/  ->  here

Note what is *not* in that chain: `dspic33ak-hal-starter`. Nine of the ten
NORA-HAL snapshots are published through the starter, because the starter carries
a `src/hal_<module>/` copy of each. It has no CCP Input Capture module, so for
this HAL the honest upstream anchor is the audio-board project directly. Anything
else in this document would be a claim about a file that does not exist.

The direction matters more than the path. The upstream tree is where 16-bit and
32-bit capture at ~48 kHz is actually clocked by hardware; this repository cannot
run anything. A fix made here and not there would be a fork, and the next refresh
would silently revert it. **Report issues against the upstream project.**

## What the commits did

| commit | what |
|---|---|
| `a4161ef` (on `main`) | **renormalise `LICENSE`** — the blob had CRLF baked in, against this repository's own `.gitattributes` policy, so the file showed as permanently modified and `git checkout --` could not clear it. `git add --renormalize` fixed the blob; `git diff --ignore-all-space` is empty across it. |
| `21cb76a` | **rename only** — 3 files, all detected as R100, 0 insertions and 0 deletions. The namespace change and the `include/` flattening are therefore reviewable without any content in the diff. |
| `8de6f33` | **content refresh** — `src/` and `tests/` replaced with the upstream bytes. 14 files changed, 947 insertions, 330 deletions. |

`prepare/v1.0.0` was deleted. It was a superseded release-prep branch whose only
difference from `main` was a weaker `.gitattributes` and `.gitignore`.

### The rename mapping

    include/dspic33ak_ccp_input_capture.h      -> src/nora_ccp_input_capture.h
    include/dspic33ak_ccp_input_capture_reg.h  -> src/nora_ccp_input_capture_dspic33ak_reg.h
    src/dspic33ak_ccp_input_capture.c          -> src/nora_ccp_input_capture_dspic33ak.c

The public header lost the chip name entirely, because it is processor-neutral:
one header, one backend per silicon family. The two implementation files kept it
as a `_dspic33ak` suffix. That tag is the device family this backend drives — not
`_dspic33a`, which is the *core* family (dsPIC33A) and one level too coarse. A
dsPIC33CK backend would be `_dspic33ck`, never `_dspic33c`.

`include/` is gone: the header now sits beside its backend, matching the nine
sibling repositories and the upstream module folder this snapshot comes from.
Headers are included by bare name, so a consumer changes only the include path.

The refresh also brought in files this repository never had:
`nora_ccp_input_capture_dspic33ak_fast.h` (hot-path static inlines),
`nora_ccp_input_capture_conf_dspic33ak.h_example`, `src/README.md`, and the two
fake-`xc.h` trees plus three test cases under `tests/`.

## Proof of identity with the upstream tree

Blob hashes, so EOL policy cannot disturb the comparison: git normalises line
endings into the blob on both sides, and this repository's working tree is CRLF
while the upstream one is not.

`src/` — **6 of 6 identical**

| file | blob | bytes |
|---|---|---|
| `README.md` | `ebedab279aec` | 6847 |
| `nora_ccp_input_capture.h` | `676c033fc895` | 7893 |
| `nora_ccp_input_capture_conf_dspic33ak.h_example` | `c0e9166f2fc8` | 638 |
| `nora_ccp_input_capture_dspic33ak.c` | `c811b8b6d8c6` | 17898 |
| `nora_ccp_input_capture_dspic33ak_fast.h` | `2d607a72d04b` | 5729 |
| `nora_ccp_input_capture_dspic33ak_reg.h` | `cb812088ff7e` | 2630 |

`tests/` — **8 of 9 identical**

| file | blob | bytes |
|---|---|---|
| `fake_xc/xc.h` | `da7516c4d4db` | 6758 |
| `fake_xc_no_ccp9/xc.h` | `dafc490b9bc9` | 6622 |
| `out/.gitignore` | `d6b7ef32c847` | 14 |
| `test_header_ak128.c` | `cc1aa1a4c277` | 146 |
| `test_header_api.c` | `3cfdfaccbc05` | 177 |
| `test_header_reg.c` | `245d055f2e4b` | 300 |
| `test_unsupported.c` | `a1f41226ee4d` | 3322 |
| `test_validation.c` | `b66dd0128d30` | 7192 |
| `run_host_tests.ps1` | `da67606121a2` (upstream `d2099daf1f47`) | **differs** |

The one difference is deliberate and is the minimum possible. Upstream the HAL
sits at `<repo>/src/hal_ccp_input_capture` and the runner resolves `$repoRoot`
two levels up; here the module is published flat, so `$halDir` is `<repo>/src`
and `$repoRoot` is one level up. Two assignment lines changed and a comment
states the change in the file itself. (The SPDX header was restored here first;
upstream carries it too since 2026-08-09, so it is no longer part of the
difference.) Every test `.c`
file was checked to be path-free and is published verbatim — the cases
themselves are upstream's, unedited.

## What actually changed in the content refresh

Method: reverse-normalise each new file (`nora_` → `dspic33ak_`, `NORA_` →
`DSPIC33AK_`, then collapse the `_dspic33ak` backend tag out of file names,
include guards and backend-private macros) and diff against the pre-rename blob.
Whatever survives that is, by construction, not naming.

| file | + | − | of which non-comment |
|---|---|---|---|
| `nora_ccp_input_capture.h` | 19 | 27 | +1 / −15 |
| `nora_ccp_input_capture_dspic33ak_reg.h` | 1 | 2 | 0 / 0 |
| `nora_ccp_input_capture_dspic33ak.c` | 114 | 55 | +85 / −44 |

`_reg.h`'s entire residue is a dropped `// SPDX-FileCopyrightText: 2026 SulaoLab`
line — see the SPDX note below.

### The public header: 15 lines removed, 1 added

The 15 removed non-comment lines are the whole device-selection block, and they
are the substance of this migration:

```c
-#define DSPIC33AK_CCP_DEV_AK512       (1)
-#define DSPIC33AK_CCP_DEV_UNSUPPORTED (0)
-#if defined(__dsPIC33AK512MPS512__)
-#define DSPIC33AK_CCP_DEVICE DSPIC33AK_CCP_DEV_AK512
-#elif defined(__dsPIC33AK128MC106__)
-#if defined(DSPIC33AK_CCP_ICAP_ALLOW_UNSUPPORTED_STUBS)
-#error "dsPIC33AK128MC106 CCP Input Capture support is not implemented yet."
-#error "This device is not supported by the dsPIC33AK CCP Input Capture HAL."
```

Public `#define`s in the header therefore go from **6 to 1**. The device
whitelist, the two `#error`s, and the opt-in escape hatch
`DSPIC33AK_CCP_ICAP_ALLOW_UNSUPPORTED_STUBS` are all gone. The header is now
device-neutral: it compiles for any part, including one with no CCP inventory.

The guarantee did not disappear, it moved into the backend and got keyed on what
the DFP header actually provides rather than on a device name:

```c
#if defined(CCP9CON1) && defined(_IFS4_CCP9IF_MASK) \
 && defined(_IEC4_CCP9IE_MASK) && defined(_IPC16_CCP9IP_MASK)
#define NORA_CCP_DSPIC33AK_HAS_FULL_CCP_MAP 1
```

On a part that fails that test every entry point still **exists** and reports "no
instance available" — which is exactly what a multi-target application needed the
opt-in macro for, now without the macro. `tests/test_unsupported.c` compiles the
backend against `fake_xc_no_ccp9/xc.h` and calls every entry point, so a function
that ends up inside the full-inventory branch only shows up there as a link
error. `dsPIC33AK128MC106` is still unimplemented; it is now simply a part the
capability test rejects.

The 1 added line is the new entry point:

```c
+void dspic33ak_ccp_icap_irq_clear(dspic33ak_ccp_inst_t inst);
```

(shown reverse-normalised; the real name is `nora_ccp_icap_irq_clear`). Public
functions go from **8 to 9** — `configure`, `isr`, `overflow`, `read`,
`set_callback`, `start`, `stop`, `timebase_hz`, and now `irq_clear`. It exists
for the application that owns the vector, wants its own per-sample handling, and
drains the FIFO itself with `read()`: that ISR still has to clear the CPU
interrupt flag, and before this it had to write `IFSx` directly — which is the
whole reason application files ended up including `<xc.h>` and the backend
register header.

### The backend: +85 / −44 non-comment

Three causes, none of them a change to what the peripheral is programmed to do:

* **Bit aliases replace pointer-and-mask tables.** The backend writes the DFP's
  `_CCPnIF` / `_CCPnIE` aliases instead of per-instance `IFSx`/`IECx` pointers
  with masks — the same change made in the i2c, uart, dma and spi-i2s-tdm HALs.
* **The capability test**, and the "no instance available" branch behind it.
* **`_fast.h`**, which took the hot-path work out of the `.c` file as `static
  inline` so the ISR pays no call for it.

## Known issue, inherited — fixed upstream on 2026-08-09

**Resolved.** Kept here because the shape of the failure is the useful part.

The host test suite stopped at the `test_validation` stage, and the examples build
failed the same way: `tests/fake_xc/xc.h` defined the `_IFSx_CCPnIF_MASK`
capability macros but **not** the bare `_CCPnIF` / `_CCPnIE` bit-alias lvalues
that `nora_ccp_input_capture_dspic33ak_fast.h` and
`nora_ccp_input_capture_dspic33ak.c` write, so the compile failed with
`C2065: '_CCP1IF': undeclared identifier`. The fake header had not been updated
when this code moved onto DFP bit aliases — so the validation, callback, overflow
and timebase stages had not run since that change.

This was verified not to be an artefact of the one adapted path in
`run_host_tests.ps1`: running the upstream project's own copy of that script,
against the upstream tree, produced the identical errors. Target compilation with
XC-DSC against the real DFP was never affected — the aliases exist there, and
that is the configuration the hardware evidence below comes from.

The fix was made upstream and vendored here, so byte-identity is unbroken.
`IFSx` / `IECx` in the fake are now a union of the whole word and a single-bit
overlay: the word view keeps its `IFS1` / `IEC1` spelling through a macro, and
each alias names the overlay bit at the position its documented mask gives —
which is the linker's job on silicon. Because that overlay depends on
least-significant-bit-first bitfield allocation, which the C standard does not
promise, and because a reversed allocation would move every alias to the wrong
bit while every test still passed, `test_validation.c` now checks all 9 IE and 9
IF aliases against their masks before it tests anything else. All five stages
pass, and so does `examples/build_examples.ps1`.

### One more upstream item: SPDX regression — also fixed

The refresh had dropped `SPDX-FileCopyrightText: 2026 SulaoLab` from the files
that carried it, leaving only `SPDX-License-Identifier`, and
`nora_ccp_input_capture_dspic33ak_fast.h` carried **no SPDX line at all**. Also
fixed upstream on 2026-08-09 and vendored here: the copyright line is restored
next to each existing licence line, `_fast.h` gains both, and the host tests —
which had lost both lines — carry them again. Metadata only; no code changed.


## Comment corrections made here ahead of upstream — since converged

Everything above describes the state as published on 2026-08-08, when every file under
`src/` was byte-identical to upstream. On **2026-08-09** a documentation review found a
class of error that the identity proof above cannot see, and it was fixed here first
rather than waiting for the next upstream refresh.

**Converged later the same day, so this section is history and not an open delta.**
The corrections below are now in the audio-board tree as well: `dsp-sonora`
`fix/nora-naming-convergence` `1615e04` copied them back byte-for-byte, after
checking that each file's pre-copy blob equalled its pre-fix blob, so the identity
holds by construction rather than by inspection. That branch lands on `main`
together with the rest of the migration, which is why the chain above still names
the pre-convergence `main` commit.

* `src/README.md` — the Files table omitted `nora_ccp_input_capture_dspic33ak_fast.h`,
  which the content refresh added, and listed `LICENSE`, which is a repository-root file
  and not part of this folder.
* `src/nora_ccp_input_capture_dspic33ak_fast.h` — two comments said `dsPIC33A` where
  they mean the dsPIC33AK backend.
* `src/nora_ccp_input_capture_conf_dspic33ak.h_example` — the banner said "the NORA
  dsPIC33A CCP backend". Found only after the sweep above, because a `.c`/`.h` filter
  never opened it; see the third blind spot below.

No executable code changed. The edits are comments and Markdown; the compiled
result is unchanged.

What is claimed, precisely, is `Sonora == Starter` for every shared HAL file. It is
deliberately **not** stated as byte identity across the whole fleet:
`dsp-sonora-dual-partition` carries intentionally divergent variants of some
backends and is reconciled separately.

### Why the proof in "Proof of identity" does not catch this

Step 3 reverse-normalises the NORA names back to `dspic33ak_*` and diffs against the
pre-rename blob, so whatever is left is not naming. Two error classes cancel out exactly
in that diff and are therefore invisible to it. Two more slipped past the sweep that was
supposed to back the diff up, for a different reason: the sweep's own shape -- which
extensions it opened, which pattern it matched -- decided what it was able to see.

* **A document reference to a file that was renamed.** A prose mention of
  `nora_<mod>_hw.{c,h}` reverse-normalises to `dspic33ak_<mod>_hw.{c,h}`, which is the
  *correct* pre-rename name — the diff is empty, yet the file is now called
  `nora_<mod>_dspic33ak_hw.{c,h}` and the reference is dead. The same cancellation hides
  `Nora` vs `NORA` and `dsPIC33A` vs `dsPIC33AK`: both sides of the diff are naming, so
  naming errors are exactly what it is blind to.
* **A document that omits a file the refresh added.** An absent line produces no diff
  line at all.
* **A sweep whose file-extension filter is narrower than the tree.** A `.c`/`.h` sweep
  cannot see a defect in a `.h_example` file. The file is present, the pattern matches
  nothing, and the empty result reads as "clean".
* **A grep shape that cannot express the name it is looking for.** `NORA_NVM_[A-Z][a-z]`
  was used to find mixed-case function names and silently cannot match
  `NORA_NVM_CRCPreflight`, because two capitals follow the prefix. The sweep returned a
  strict subset of the real hits and looked complete.

These blind spots were observed across the NORA-HAL migration fleet; the subset that
affected *this* repository is the list above. None of them is detectable by
reverse-normalisation. What does detect them is resolving every `nora_*.{c,h}`
mentioned in prose against the actual contents of `src/`, reading every
`dsPIC33A` / `Nora` hit rather than counting them, and — for the last two — letting
the tree decide which extensions the sweep covers and searching for exact names
rather than for a pattern that merely resembles them. That is how these were found.

## Hardware evidence, with its scope

The upstream tree is the audio-board project, and these sources are compiled into
firmware that runs there: XC-DSC 3.31.01, dsPIC33AK-MP_DFP 1.3.185,
dsPIC33AK512MPS512 revision 1, with CCP1 and CCP2 capturing at approximately
48 kHz.

State the limits honestly:

* The measured configuration is 32-bit free-running capture on the rising edge
  with the peripheral clock. The other edge modes, the postscaler settings, the
  16-bit path and the CLKGEN13 clock source are exercised by the host validation
  tests, not by that hardware run.
* CCP3 through CCP9 are supported by the same table-driven backend and were not
  individually clocked on hardware.
* `dsPIC33AK128MC106` is a part the capability test rejects. That path is
  compile-verified (`test_unsupported.c`) and has never run on that silicon.
* The host suite runs to completion again as of 2026-08-09 (all five stages, both
  device defines, both fake DFPs), so the validation-test claims above rest on a
  run of this snapshot's own copy rather than on the upstream project's record of
  the stages passing before the bit-alias change.

## Consumer impact

1. Rename call sites: `dspic33ak_ccp_` → `nora_ccp_`, `DSPIC33AK_CCP` →
   `NORA_CCP`. There are no compatibility aliases, by design.
2. Change the include path from `include/` to `src/`. Header names are still
   included bare.
3. Drop `DSPIC33AK_CCP_ICAP_ALLOW_UNSUPPORTED_STUBS` if a `conf.h` or build
   defines it. It no longer exists, and nothing replaces it — the behaviour it
   bought is now unconditional.
4. If an application-owned ISR was writing `IFSx` by hand to clear the capture
   flag, it can call `nora_ccp_icap_irq_clear()` and stop including `<xc.h>` and
   the backend register header.
5. Nothing about the programmed peripheral behaviour changed, so a consumer that
   only renames should see identical capture behaviour.
