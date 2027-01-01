# The game's functions written anew

Single functions of the game as native code, and how they are proven to be the same. 60 files, 936 functions. [The handbook](README.md)

Made from the source by `GT5/scripts/handbook.py`; a mistake here is a mistake in a comment there.

| File | What it is for |
|---|---|
| [drawless\_key.h](#drawless_keyh) | GT5\_DRAWLESS=3 / 4 (native\_w018CAD00.c): the key of the vertex block the geometry job w018CAD00 is about to convert, from its local store at op 42's first call ... |
| [gen\_cad00\_f6c0.py](#gen_cad00_f6c0py) | Cut w018CAD00's routine 0xF6C0 (the batch cull for mirror records) out of the job's lifted source, for native\_cad00.c. |
| [gen\_ppu\_leaf.py](#gen_ppu_leafpy) | Native PPU leaf functions, made at build time from this copy's own lift (scripts/ppu\_native\_patch.py imports this; nothing of the lifted code is shipped). |
| [gen\_w01606C00\_7DC8.py](#gen_w01606c00_7dc8py) | Make blk\_7DC8.inc: the body of the lifted 0x7DC8, verbatim, with one line added. |
| [gen\_w01606C00\_blocks.py](#gen_w01606c00_blockspy) | Cut the exact ("slow") blocks of the native 0x8038 out of the lifted source. |
| [gt5\_direct\_bi.c](#gt5_direct_bic) | The run-time half of the direct branches (gt5\_direct\_bi.h, scripts/spu\_native\_patch.py --direct-bi) |
| [gt5\_direct\_bi.h](#gt5_direct_bih) | Direct branches in the lifted SPU job images. |
| [native\_cad00.c](#native_cad00c) | w018CAD00 (GT5's per-batch geometry job, "GPUSyncArray") as native code: n\_cad00. |
| [native\_carbend.h](#native_carbendh) | Car parts whose matrices are other ones in every picture, for GT5\_CAR\_KEEP (part of native\_carkeep.h). |
| [native\_carkeep.h](#native_carkeeph) | GT5\_CAR\_KEEP: car batches kept finished across pictures (part of native\_w018CAD00.c). |
| [native\_carmorph.h](#native_carmorphh) | Car parts between two levels of detail, for GT5\_CAR\_KEEP (part of native\_carkeep.h). |
| [native\_carpose.h](#native_carposeh) | Car parts with matrices of their own, for GT5\_CAR\_KEEP (part of native\_carkeep.h). |
| [native\_carrec.h](#native_carrech) | GT5\_CAR\_REC=\<file\>: whole pictures' car jobs written to a file (part of native\_w018CAD00.c). For development |
| [native\_carstore.h](#native_carstoreh) | Where the finished car parts lie (part of native\_carkeep.h; the memory is rsx\_kept.h's). |
| [native\_common.h](#native_commonh) | Shared by the native\_\<image\>.c files: register and local-store access as \_\_m128i, the float pieces, and the rules they rest on. |
| [native\_fma.h](#native_fmah) | The fused multiply-adds of the sound natives (native\_mixer.c, native\_jFE031AF6.c, native\_jEB79FDFC.c) in a build without FMA (GT5\_CPU=avx or sse42). |
| [native\_geo.h](#native_geoh) | The one switch shared by the native x86 replacements of lifted SPU functions in GT5's worker job images (native\_w01606C00.c, native\_w0163C080.c, ...). |
| [native\_geo\_switch.c](#native_geo_switchc) | GT5\_NATIVE\_GEO, the switch of the native SPU replacements (native\_geo.h). Includes no spu\_recomp.h |
| [native\_grass.c](#native_grassc) | The grass job (w0163C080; w017A5980 in the 2.xx versions, native\_grass\_2xx.c), one page of tufts at a time |
| [native\_grass\_2xx.c](#native_grass_2xxc) | native\_grass.c for the grass job of 2.01, 2.11 and 2.17 (w017A5980): the same job at other addresses and in other registers, with one thing more |
| [native\_j5DA19516.c](#native_j5da19516c) | The two filters of GT5's echo job (socedly, lifted image j5DA19516, the same program in every version of the game) as native code. |
| [native\_j75BFE68A.c](#native_j75bfe68ac) | The job manager of GT5's job lists (j75BFE68A, the same program in every version of the game), its claim |
| [native\_jEB79FDFC.c](#native_jeb79fdfcc) | Native x86 fast paths for the FFT loops of GT5's EQ / loudness SPU job (socepdideq, lifted image jEB79FDFC). |
| [native\_jFE031AF6.c](#native_jfe031af6c) | Native x86 fast paths for the hot loops of GT5's reverb SPU job (socetverb, lifted image jFE031AF6). |
| [native\_mixer.c](#native_mixerc) | Native x86 fast paths for the hot loops of GT5's sound mixer SPU job (socisynth, lifted image jD58063CD). See notes.md for what each loop computes. |
| [native\_mixer.h](#native_mixerh) | Native fast paths for the mixer job jD58063CD: see native\_mixer.c and notes.md. |
| [native\_ports.py](#native_portspy) | The native SPU functions of version 1.00's job images in the images of the other game versions. |
| [native\_sgen.h](#native_sgenh) | The run-time half of a WWS job that sgen\_gen.py has written as ordinary C at build time from this copy's own game files (sgen\_\<image\>\_gen.inc). |
| [native\_skept.h](#native_skepth) | Kept draws from inside the model program (libs/video/rsx\_scene.h of the runtime) |
| [native\_snd.c](#native_sndc) | The switch and the run-both-and-compare mode of the native sound fast paths (native\_snd.h): reverb native\_jFE031AF6.c, EQ native\_jEB79FDFC.c. |
| [native\_snd.h](#native_sndh) | Shared pieces of the native fast paths for GT5's sound modules other than the mixer (native\_jFE031AF6.c = reverb "socetverb", native\_jEB79FDFC.c = EQ ... |
| [native\_trees.c](#native_treesc) | The job that puts the trees beside a track together |
| [native\_trees\_201.c](#native_trees_201c) | native\_trees.c for the trees' job of 2.01 (w017A9900): the same job at other addresses and in other registers, with a look at the memory that is left before ... |
| [native\_trees\_2xx.c](#native_trees_2xxc) | native\_trees.c for the trees' job of 2.11 and 2.17 (w01534E80) |
| [native\_v8.h](#native_v8h) | The natives' eight-wide code on a processor without AVX2 (GT5\_CPU=avx-fma, avx, sse42). |
| [native\_voicefx.c](#native_voicefxc) | A place in GT5's sound mixer job (socisynth, jD58063CD) where one voice's samples are complete |
| [native\_w01603480.c](#native_w01603480c) | The hot function of GT5's cockpit job w01603480 |
| [native\_w01606C00.c](#native_w01606c00c) | Native x86 replacements for lifted SPU functions of GT5's job image w01606C00 (EBOOT vaddr 0x01606C00, loaded at local store 0x4000). |
| [native\_w0163C080.c](#native_w0163c080c) | Native x86 replacements for lifted SPU functions of GT5's job image w0163C080 (EBOOT vaddr 0x0163C080, loaded at local store 0x4000): |
| [native\_w018C3A80.c](#native_w018c3a80c) | The program that makes the car jobs, with kept car parts left out of the queue (GT5\_CAR\_KEEP, native\_carkeep.h; without it these three hooks are a test each). |
| [native\_w018CAD00.c](#native_w018cad00c) | The triangle cull of GT5's per-batch geometry job w018CAD00 (workload 4, "GPUSyncArray"), and who does it: the SPU code as on the PS3, or the graphics card. |
| [native\_wgen.h](#native_wgenh) | The run-time half of a generated native WWS job |
| [ppu\_native.cpp](#ppu_nativecpp) | Native PPU functions: switch, counters and compare mode (see ppu\_native.h). |
| [ppu\_native.h](#ppu_nativeh) | Native PPU functions: the run-time half (scripts/ppu\_native\_patch.py, src/native/ppu\_natives.txt). |
| [sgen\_gen.py](#sgen_genpy) | A whole WWS job image as ordinary C, made at build time from this copy's own game files. |
| [sgen\_w01695680.c](#sgen_w01695680c) | The WWS job w01695680 ("MdlSetJobArray": what is seen of every model of the track and scenery, and its drawing commands) as ordinary C, which sgen\_gen.py ... |
| [skept\_dear.h](#skept_dearh) | Is a kept model worth keeping? The rule alone, for native\_skept.h; test: GT5/linux/test\_skept\_dear.cpp. |
| [skept\_seen.h](#skept_seenh) | Was this key there in the picture before, or in this one already? The rule alone, for native\_skept.h; test: GT5/linux/test\_skept\_seen.cpp. |
| [spu\_native.c](#spu_nativec) | The switch and the compare mode for native SPU functions (spu\_native.h). |
| [spu\_native.h](#spu_nativeh) | Native replacements of lifted SPU functions (see scripts/spu\_native\_patch.py and natives.txt). |
| [spu\_prof.py](#spu_profpy) | How often each branch of the busiest SPU jobs' code runs, for the compiler. |
| [wgen\_gen.py](#wgen_genpy) | An SPU job image (a WWS job, a SPURS job, the WWS job manager) as native code, made at build time from this copy's own game files. |
| [wgen\_j75BFE68A.c](#wgen_j75bfe68ac) | The WWS job manager j75BFE68A (the policy module every WWS job runs under) as native code |
| [wgen\_jD58063CD.c](#wgen_jd58063cdc) | The sound job jD58063CD (socisynth: the mixer, its filters and resampler) as native code |
| [wgen\_jEB79FDFC.c](#wgen_jeb79fdfcc) | The sound job jEB79FDFC (socepdideq: the EQ) as native code |
| [wgen\_jFE031AF6.c](#wgen_jfe031af6c) | The sound job jFE031AF6 (socetverb: the reverb) as native code |
| [wgen\_w01606C00.c](#wgen_w01606c00c) | The WWS job w01606C00 (a geometry job; its hand-written natives stay where they hook) as native code |
| [wgen\_w0163C080.c](#wgen_w0163c080c) | The WWS job w0163C080 (a geometry job; its hand-written natives stay where they hook) as native code |
| [wgen\_w01695680.c](#wgen_w01695680c) | The WWS job w01695680 ("MdlSetJobArray", the model drawing job) as native code |
| [wgen\_w018CAD00.c](#wgen_w018cad00c) | The WWS job w018CAD00 (the per-batch geometry and cull job) as native code |

## drawless_key.h

[GT5/src/native/drawless\_key.h](../../GT5/src/native/drawless_key.h), 231 lines

GT5\_DRAWLESS=3 / 4 (native\_w018CAD00.c): the key of the vertex block the geometry job w018CAD00 is about to convert, from its local store at op 42's first call of 0x57D8. Plain C on the local store's bytes and a few register words, so the unit test runs it on captured jobs outside the game.

- [`dlk_rotl(uint64_t x, int r)`](../../GT5/src/native/drawless_key.h#L31)
- [`dlk_round(uint64_t acc, uint64_t in)`](../../GT5/src/native/drawless_key.h#L32)
- [`dlk_merge(uint64_t acc, uint64_t v)`](../../GT5/src/native/drawless_key.h#L33)
- [`dlk_xxh64(const uint8_t* p, uint32_t len, uint64_t seed)`](../../GT5/src/native/drawless_key.h#L34)
- [`dlk_be32(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/drawless_key.h#L60)
- [`dlk_be16(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/drawless_key.h#L65)
- [`dlk_block(const uint8_t* ls, const dlk_regs* r, dlk_job* j)`](../../GT5/src/native/drawless_key.h#L89): the block's place, size and index count only (what every mode counts): DLK\_GUARD when out of range
- [`dlk_prog(const uint8_t* ls, dlk_job* j)`](../../GT5/src/native/drawless_key.h#L105): the program (the job's copy, ctx+0x1C0): halfword records from P + 2, op in the high byte, the record's halfwords at 0x10A00 + op.
- [`dlk_known(const dlk_job* j)`](../../GT5/src/native/drawless_key.h#L129)
- [`dlk_hash(const uint8_t* ls, const dlk_regs* r, dlk_job* j)`](../../GT5/src/native/drawless_key.h#L137): the hash over the program, input \[op 7's argument, op 12's argument + 16), the vertex map and the attribute descriptors (after dlk\_block and dlk\_prog): the key of a known program, the batch's identity for any other
- [`dlk_key(const uint8_t* ls, const dlk_regs* r, dlk_job* j)`](../../GT5/src/native/drawless_key.h#L157): the whole key; DLK\_PROGRAM: another program, DLK\_GUARD: something out of range (the ordinary job runs)
- [`dlk_sample(const uint8_t* ls, const dlk_regs* r, const dlk_job* j)`](../../GT5/src/native/drawless_key.h#L169): GT5\_DRAWLESS diagnostics (1-4): which batches are followed, the same ones every frame. From the program, the block's shape and the first 64 static bytes only (cheap), so a batch is always or never in the sample.
- [`dlk_lock(dlk_stripe* s)`](../../GT5/src/native/drawless_key.h#L193)
- [`dlk_unlock(dlk_stripe* s)`](../../GT5/src/native/drawless_key.h#L198)
- [`dlk_find(dlk_stripe* s, uint64_t k0, uint64_t k1)`](../../GT5/src/native/drawless_key.h#L201): the entry with this key whose bytes are all still in the ring, or NULL
- [`dlk_bytes(const dlk_stripe* s, const dlk_ent* e)`](../../GT5/src/native/drawless_key.h#L209)
- [`dlk_store(dlk_stripe* s, uint64_t k0, uint64_t k1, const uint8_t* src, uint32_t len)`](../../GT5/src/native/drawless_key.h#L213): keep len (\<= DLK\_MAX) bytes under the key; the slot: the same key's, else an empty one, else one whose bytes are gone, else the oldest of the 8 the key may use

## gen_cad00_f6c0.py

[GT5/src/native/gen\_cad00\_f6c0.py](../../GT5/src/native/gen_cad00_f6c0.py), 106 lines

Cut w018CAD00's routine 0xF6C0 (the batch cull for mirror records) out of the job's lifted source, for native\_cad00.c.

- [`main()`](../../GT5/src/native/gen_cad00_f6c0.py#L46)

## gen_ppu_leaf.py

[GT5/src/native/gen\_ppu\_leaf.py](../../GT5/src/native/gen_ppu_leaf.py), 356 lines

Native PPU leaf functions, made at build time from this copy's own lift (scripts/ppu\_native\_patch.py imports this; nothing of the lifted code is shipped).

- [`find_function(text, name)`](../../GT5/src/native/gen_ppu_leaf.py#L46): (start, end) of `void <name>(ppu_context* ctx) {` .. the closing `}` line, or None.
- [`fn_sha1(ftext)`](../../GT5/src/native/gen_ppu_leaf.py#L58)
- [`analyse(ftext)`](../../GT5/src/native/gen_ppu_leaf.py#L63): (registers used \[(field, index or None)\], reason refused or None) for one lifted function.
- [`_local(f, i)`](../../GT5/src/native/gen_ppu_leaf.py#L97)
- [`_localize(body)`](../../GT5/src/native/gen_ppu_leaf.py#L101)
- [`_shadow(body)`](../../GT5/src/native/gen_ppu_leaf.py#L112): The guest accesses of a localized body sent to the shadow log, or None (an access of another shape).
- [`_written(text)`](../../GT5/src/native/gen_ppu_leaf.py#L134): Locals a text may write: assigned, incremented, or with their address taken.
- [`_vector_pass(loc)`](../../GT5/src/native/gen_ppu_leaf.py#L156): (new body text, set of vector registers written) or None when the body has no vector statement it takes.
- [`generate(ftext, name, sym_native, sym_shadow)`](../../GT5/src/native/gen_ppu_leaf.py#L303): C++ text of the native (and compare) form of lifted function `name` (its full text `ftext`), or (None, reason).

## gen_w01606C00_7DC8.py

[GT5/src/native/gen\_w01606C00\_7DC8.py](../../GT5/src/native/gen_w01606C00_7DC8.py), 131 lines

Make blk\_7DC8.inc: the body of the lifted 0x7DC8, verbatim, with one line added.

The native 0x7DC8 is the lifted function itself (every statement, every interrupt check, the same exits) plus a fast-forward at the head of its inner loop (label 0x7F10): NX7\_FAST\_FORWARD, a macro of native\_w01606C00.c, runs all but the last pass of the row natively and leaves what those passes leave -- the local-store lines stored and the loop-carried registers r13, r15, r16 -- after which the lifted statements do the last pass, which assigns every other register of the pass.

- [`strip(s)`](../../GT5/src/native/gen_w01606C00_7DC8.py#L81): A statement line without twin assignments, register reloads and what the branch writes back.
- [`main(src, outdir, port=None)`](../../GT5/src/native/gen_w01606C00_7DC8.py#L91)

## gen_w01606C00_blocks.py

[GT5/src/native/gen\_w01606C00\_blocks.py](../../GT5/src/native/gen_w01606C00_blocks.py), 162 lines

Cut the exact ("slow") blocks of the native 0x8038 out of the lifted source.

native\_w01606C00.c runs most cells of the grid on a hand-written fast path. Whatever the fast path does not cover (the function's start, the per-row header, an unusual cell, and the last run of every basic block, which is what the registers hold when the function returns) runs as the lifted code itself. This script copies those statements out of the job's spu\_recomp.c, unchanged but for:

- [`convert(line, end_labels, const_loads)`](../../GT5/src/native/gen_w01606C00_blocks.py#L46)
- [`block(lines, first, last, end_labels, const_loads=False, bbs=False)`](../../GT5/src/native/gen_w01606C00_blocks.py#L66): Statements of lines\[first..last\] (0-based, inclusive). Returns (text, number of basic blocks).
- [`main(src, outdir, port=None)`](../../GT5/src/native/gen_w01606C00_blocks.py#L89)

## gt5_direct_bi.c

[GT5/src/native/gt5\_direct\_bi.c](../../GT5/src/native/gt5_direct_bi.c), 281 lines

The run-time half of the direct branches (gt5\_direct\_bi.h, scripts/spu\_native\_patch.py --direct-bi): one switch and one check for every image, the confirmation that an image's entries are what the dispatcher resolves for a context, and the \[direct-bi\] lines.

In the log: `[direct-bi]`

- [`dbi_init(void)`](../../GT5/src/native/gt5_direct_bi.c#L52)
- [`dbi_listed_off(const char* name)`](../../GT5/src/native/gt5_direct_bi.c#L73)
- [`gt5_dbi_register(gt5_dbi_image* im)`](../../GT5/src/native/gt5_direct_bi.c#L81): From the image's constructor (its patched lift), before any SPU code runs.
- [`gt5_dbi_ctx_branch(spu_context* ctx)`](../../GT5/src/native/gt5_direct_bi.c#L95): g\_spu\_direct\_dispatch (the runtime's interrupt path): ctx-\>pc in the context's own image -- its switch when it has direct branches and they are on, else the dispatcher (the switch sets the trampoline itself when it does ...
- [`gt5_dbi_iret_branch(spu_context* ctx)`](../../GT5/src/native/gt5_direct_bi.c#L109): g\_spu\_direct\_iret (the runtime's interrupt return, n\_static 22 Nov 2026): the registers are back and ctx-\>pc is srr0, the interrupted point -- an entry of the image the dispatcher resolves it in (the resident slot over ...
- [`gt5_dbi_confirm(spu_context* ctx, const gt5_dbi_image* im0)`](../../GT5/src/native/gt5_direct_bi.c#L145): The branch to ctx-\>pc: is the dispatcher's answer the image's function there? If so, remember for this thread the range around pc where it is, for this state of the context.
- [`gt5_dbi_check(spu_context* ctx, gt5_dbi_image* im)`](../../GT5/src/native/gt5_direct_bi.c#L191): GT5\_DIRECT\_BI=2: the dispatcher's own answer for this branch. 1 = the same function.
- [`dbi_image_at(const spu_context* ctx)`](../../GT5/src/native/gt5_direct_bi.c#L220): static2\_spu (24 Nov 2026): the image the dispatcher resolves ctx-\>pc in -- the first resident code slot over it, else the context's image -- when it has direct branches and they are on.
- [`gt5_dbi_call_at(spu_context* ctx)`](../../GT5/src/native/gt5_direct_bi.c#L234): A call to ctx-\>pc (host\_depth counted by the caller, as in a lifted call bracket): the image's call switch, which calls the entry's function as the dispatcher's plain path would, else calls the dispatcher.
- [`gt5_dbi_branch_at(spu_context* ctx)`](../../GT5/src/native/gt5_direct_bi.c#L249): A branch to ctx-\>pc, as a trampoline the drain loop calls after its per-step work (never with ctx-\>pc at that drain's return point: the caller makes sure).
- [`gt5_dbi_find(const char* name)`](../../GT5/src/native/gt5_direct_bi.c#L262): An image's descriptor, for natives that take its direct branches themselves (NULL: none built).
- [`gt5_dbi_harness_mode(int m)`](../../GT5/src/native/gt5_direct_bi.c#L268)
- [`gt5_dbi_harness_find(const char* name)`](../../GT5/src/native/gt5_direct_bi.c#L269)
- [`gt5_dbi_ab_poll(void)`](../../GT5/src/native/gt5_direct_bi.c#L274): PS3\_AB\_PERIOD=\<s\> PS3\_AB\_WHAT=directbi: every image's mode and 0 alternate (polled by a caller that runs often whatever the mode: the w018CAD00 job's output allocator).

## gt5_direct_bi.h

[GT5/src/native/gt5\_direct\_bi.h](../../GT5/src/native/gt5_direct_bi.h), 174 lines

Direct branches in the lifted SPU job images.

In the log: `[direct-bi]`

- [`gt5_dbi_step_ok(const spu_context* ctx)`](../../GT5/src/native/gt5_direct_bi.h#L102)
- [`gt5_dbi_call_ok(const spu_context* ctx)`](../../GT5/src/native/gt5_direct_bi.h#L115): A call through a register (static2\_spu): the lift calls the dispatcher right there (`spu_indirect_branch(ctx)` in the call bracket), not from the drain loop, so the drain's per-step conditions -- an interrupt pending ...
- [`gt5_dbi_confirmed(spu_context* ctx, const gt5_dbi_image* im)`](../../GT5/src/native/gt5_direct_bi.h#L122)
- [`gt5_dbi_ready_call(spu_context* ctx, const gt5_dbi_image* im)`](../../GT5/src/native/gt5_direct_bi.h#L131)
- [`gt5_dbi_ready(spu_context* ctx, const gt5_dbi_image* im)`](../../GT5/src/native/gt5_direct_bi.h#L139)
- [`gt5_dbi_route(const spu_context* ctx, int from_kind)`](../../GT5/src/native/gt5_direct_bi.h#L158): A target outside the image's own entries (ctx-\>pc): the image the dispatcher would resolve it in, if that is the other kind and has direct branches -- from a WWS job's code (kind 1) with no resident slot over the ...

## native_cad00.c

[GT5/src/native/native\_cad00.c](../../GT5/src/native/native_cad00.c), 817 lines

w018CAD00 (GT5's per-batch geometry job, "GPUSyncArray") as native code: n\_cad00.

In the log: `[cad00]`

- [`cad_mode(void)`](../../GT5/src/native/native_cad00.c#L103)
- [`cad_report(FILE* f)`](../../GT5/src/native/native_cad00.c#L105)
- [`cad_reset(void)`](../../GT5/src/native/native_cad00.c#L123)
- [`cad_fnv(const uint8_t* p, uint32_t n)`](../../GT5/src/native/native_cad00.c#L143): the image this was written for
- [`cad_image_ok(const uint8_t* ls)`](../../GT5/src/native/native_cad00.c#L165)
- [`cad_u(uint32_t a, uint32_t b, uint32_t c, uint32_t d)`](../../GT5/src/native/native_cad00.c#L183)
- [`cad_eq(u128 a, u128 b)`](../../GT5/src/native/native_cad00.c#L184)
- [`cad_splat(u128 a)`](../../GT5/src/native/native_cad00.c#L185)
- [`cad_b(u128 a)`](../../GT5/src/native/native_cad00.c#L186): the four lanes, twice
- [`cad_bi(u128 a)`](../../GT5/src/native/native_cad00.c#L187)
- [`cad_rng(__m256 r, __m256i* bad)`](../../GT5/src/native/native_cad00.c#L195): SPU single precision under the SPU's MXCSR mode (round toward zero, FTZ, DAZ): the host operation gives the SPU's result when it is in the host's range, except that a zero result may be -0 where the SPU's is +0.
- [`cad_fin(__m256 r)`](../../GT5/src/native/native_cad00.c#L200): a zero is +0
- [`cad_bad(__m256i bad)`](../../GT5/src/native/native_cad00.c#L205)
- [`cad_l4_flags(const cad_l4_k* k, __m256 X, __m256 Y, __m256 Z, __m256i* bad_out)`](../../GT5/src/native/native_cad00.c#L216): the bit of each lane (the record's bit where the vertex is inside, else 0), as 0xFD60's r22
- [`cad_l4_load(const uint8_t* p, uint32_t d, __m256* X, __m256* Y, __m256* Z)`](../../GT5/src/native/native_cad00.c#L234): the 16-byte big-endian vertex lines at p (a group of four) and p + d -\> X, Y, Z (host order, eight lanes)
- [`cad_or8(__m256i v)`](../../GT5/src/native/native_cad00.c#L246): OR of the four lanes of each half, both halves
- [`cad_or4(u128 a)`](../../GT5/src/native/native_cad00.c#L253)
- [`cad_orx_w(uint32_t w)`](../../GT5/src/native/native_cad00.c#L254)
- [`cad_l4_run(spu_context* ctx, const cad_l4_in* in, u128* r21o, u128* r45o, u128* r50o)`](../../GT5/src/native/native_cad00.c#L258): 0xFD60 for one record: 1 = done natively up to its last six passes (r21 r45 r50 set for them, t\_l4 armed), 0 = nothing changed (the lifted loop runs).
- [`cad_l4_done(spu_context* ctx, u128* r62, u128* r8)`](../../GT5/src/native/native_cad00.c#L376): after the loop: the three groups its first native-entered passes stored leftovers into, and the ORs
- [`cad_bsw(__m256i v)`](../../GT5/src/native/native_cad00.c#L400)
- [`cad_frest8(__m256 w)`](../../GT5/src/native/native_cad00.c#L407): frest and fi, eight lanes: spu\_helpers.h's spu\_frest / spu\_fi (integer work on the bit fields, the hardware's fraction table) at twice the width
- [`cad_fi8(__m256 w, __m256 e)`](../../GT5/src/native/native_cad00.c#L424): fi(a = w, b = e)
- [`cad_l2_run(spu_context* ctx, const cad_l2_in* in, u128* r31o, u128* r47o)`](../../GT5/src/native/native_cad00.c#L439)
- [`cad_fcgt8(__m256i a, __m256i b, __m256i* bad)`](../../GT5/src/native/native_cad00.c#L516)
- [`cad_sel8(__m256i a, __m256i b, __m256i m)`](../../GT5/src/native/native_cad00.c#L522): selb a, b, m
- [`cad_fcgt4(__m128i a, __m128i b, __m128i* bad)`](../../GT5/src/native/native_cad00.c#L523)
- [`cad_l(u128 a)`](../../GT5/src/native/native_cad00.c#L529)
- [`cad_s(__m128i v)`](../../GT5/src/native/native_cad00.c#L530)
- [`cad_lq(const uint8_t* p)`](../../GT5/src/native/native_cad00.c#L531)
- [`cad_l3_run(spu_context* ctx, const cad_l3_in* in, u128* r21o, u128* r22o, u128* r23o, u128* r24o, ...)`](../../GT5/src/native/native_cad00.c#L532)
- [`cad_l5_run(spu_context* ctx, const cad_l5_in* in, u128* r13o, u128* r18o, u128* r8o, u128* r9o)`](../../GT5/src/native/native_cad00.c#L600)
- [`cad_no(int bit)`](../../GT5/src/native/native_cad00.c#L657)
- [`cad_prof_slot(uint32_t a)`](../../GT5/src/native/native_cad00.c#L701)
- [`cad_prof_begin(void)`](../../GT5/src/native/native_cad00.c#L702)
- [`cad_prof_end(void)`](../../GT5/src/native/native_cad00.c#L703)
- [`cad_prof_print(void)`](../../GT5/src/native/native_cad00.c#L704)
- [`cad_guard(const spu_context* ctx)`](../../GT5/src/native/native_cad00.c#L718): the entry
- [`cad_f6c0(spu_context* ctx)`](../../GT5/src/native/native_cad00.c#L757)
- [`gt5_w018CAD00_spu_func_0000F6C0_sv(spu_context* ctx)`](../../GT5/src/native/native_cad00.c#L793)
- [`cad_harness_run(spu_context* ctx, int native)`](../../GT5/src/native/native_cad00.c#L801): the harness: one run of the routine from ctx's state, lifted (0) or native (1); returns after it
- [`cad_prof_print(void)`](../../GT5/src/native/native_cad00.c#L814)

## native_carbend.h

[GT5/src/native/native\_carbend.h](../../GT5/src/native/native_carbend.h), 407 lines

Car parts whose matrices are other ones in every picture, for GT5\_CAR\_KEEP (part of native\_carkeep.h).

- [`ck_bend_test(void)`](../../GT5/src/native/native_carbend.h#L49)
- [`ck_bend_open(void)`](../../GT5/src/native/native_carbend.h#L53)
- [`ck_bend_free(ck_bent* b)`](../../GT5/src/native/native_carbend.h#L56): (locked)
- [`ck_bend_find(uint64_t k0, uint64_t k1, int make, uint32_t now)`](../../GT5/src/native/native_carbend.h#L63): locked when not NULL
- [`ck_bend_room(uint32_t now)`](../../GT5/src/native/native_carbend.h#L82): room for one more: 1, if need be instead of one nobody has asked for lately. Under no lock. A look that found none old enough isn't made again for a few pictures (ck\_store\_new)
- [`ck_bend_sane(const uint8_t* m, uint32_t bytes)`](../../GT5/src/native/native_carbend.h#L107): 0: a number no host sum may have, among these matrices (as they lie in memory)
- [`ck_bend_as(const uint8_t* m, uint32_t bytes)`](../../GT5/src/native/native_carbend.h#L139): These matrices as a job's key has them (ck\_key): only a part for which this is the same in every picture can be kept by its job in the pose it is in.
- [`ck_bend_take(uint64_t k0, uint64_t k1, const uint8_t* m0, uint32_t table, uint32_t h, ck_ent* out, ...)`](../../GT5/src/native/native_carbend.h#L148): 1: \*out is the part with these matrices: m0, or those it has in the car's table at the places h. exact: for a comparison, also while it is on trial
- [`ck_bend_holds(uint64_t k0, uint64_t k1, const uint8_t* m, uint32_t n25, uint32_t at, uint32_t vat, ...)`](../../GT5/src/native/native_carbend.h#L206): A job got these matrices: 1: the ones the block at vat was bent by, 0: others, -1: that block has been given away since. was: the block's first matrix.
- [`ck_bend_places(const uint16_t* at, const uint16_t* many, uint32_t runs)`](../../GT5/src/native/native_carbend.h#L221): a number for these places; 0: none
- [`ck_bend_learn(uint64_t k0, uint64_t k1, const uint16_t* at, const uint16_t* many, uint32_t runs, ...)`](../../GT5/src/native/native_carbend.h#L230): the matrices of this part lie there in its car's table (h: ck\_bend\_places)
- [`ck_bend_enter(uint64_t k0, uint64_t k1, uint64_t key, const uint8_t* m, uint32_t n25, uint32_t now, ...)`](../../GT5/src/native/native_carbend.h#L247): with the job A job of a part that isn't kept in this pose is about to run (key: its whole key). 1: it runs whole, its block is looked at. \*teach: from now on the part is known by its addresses
- [`ck_bend_make(const uint8_t* ls, const ck_ent* e)`](../../GT5/src/native/native_carbend.h#L276): the job has its vertices ready: put aside what it had at its command 33, and them. 0: not a part this file understands
- [`ck_bend_put(const ck_ent* e, uint32_t now)`](../../GT5/src/native/native_carbend.h#L314): the job's draw is known as well (e)
- [`ck_bend_said(uint64_t k0, uint64_t k1, int same, uint32_t now)`](../../GT5/src/native/native_carbend.h#L332): the comparison with a job came out so
- [`ck_test_parts(ck_test_part* to, int max)`](../../GT5/src/native/native_carbend.h#L343)
- [`ck_test_ask(const ck_test_part* q, uint32_t table, uint32_t h, float t, uint32_t* vat)`](../../GT5/src/native/native_carbend.h#L364)
- [`ck_test_right(const ck_test_part* q, uint32_t table, uint32_t shift, float t, uint32_t vat)`](../../GT5/src/native/native_carbend.h#L372): the block at vat against one worked out for it alone; shift: with the matrices that lie so many further on
- [`ck_test_elsewhere(const ck_test_part* q, uint32_t shift)`](../../GT5/src/native/native_carbend.h#L396): the same part hangs on other matrices, too: `shift` further on. The number of those places
- [`ck_test_ring_at(void)`](../../GT5/src/native/native_carbend.h#L405): how far the small ring has gone: another number after every block

## native_carkeep.h

[GT5/src/native/native\_carkeep.h](../../GT5/src/native/native_carkeep.h), 1772 lines

GT5\_CAR\_KEEP: car batches kept finished across pictures (part of native\_w018CAD00.c).

The geometry job w018CAD00 turns one batch of a car into one draw, in every pass of every picture: it unpacks the batch's vertices, blends and bends them, sorts out triangles, converts all vertices into the draw's format and copies them with the triangles left into a ring for the graphics side. A race runs 800-1450 of them a picture (25-45 ms of processor time over all workers), and most make the vertices they made the picture before: the vertices are in the car's own space, the camera and the car's place only decide which triangles go. The PS3 had to: its graphics chip had no room for back faces and triangles off the screen, and the ring no room for anything that stays.

In the log: `[car-keep]`, `[car-store]`

- [`ck_lock(volatile long* l)`](../../GT5/src/native/native_carkeep.h#L183): (who holds one may have been put aside in the middle of it, by one of these on a PC with few cores: after a while its core is wanted more than a look)
- [`ck_unlock(volatile long* l)`](../../GT5/src/native/native_carkeep.h#L187)
- [`ck_h_start(ck_h* h, uint64_t seed)`](../../GT5/src/native/native_carkeep.h#L285)
- [`ck_h_row(__m256i acc, __m256i d, __m256i k)`](../../GT5/src/native/native_carkeep.h#L291)
- [`ck_h_mix(__m256i acc, __m256i k)`](../../GT5/src/native/native_carkeep.h#L296)
- [`ck_h_add(ck_h* h, const uint8_t* p, uint32_t len)`](../../GT5/src/native/native_carkeep.h#L302): len: a multiple of 16
- [`ck_fin(uint64_t x)`](../../GT5/src/native/native_carkeep.h#L322)
- [`ck_h_end(const ck_h* h, uint64_t len, uint64_t* k0, uint64_t* k1)`](../../GT5/src/native/native_carkeep.h#L323)
- [`ck_is_pal(const ck_job* j, uint32_t cur, uint32_t s)`](../../GT5/src/native/native_carkeep.h#L352)
- [`ck_read(const uint8_t* ls, uint32_t base, ck_job* j)`](../../GT5/src/native/native_carkeep.h#L355): 1: a batch this file reads. The programs of the five releases are made of these ops; ops 18 and 28 (another block for the blend, a condition), one the length table doesn't know or an op twice: not ours
- [`ck_key(const uint8_t* ls, uint32_t base, const ck_job* j, uint64_t* k0, uint64_t* k1, int bare)`](../../GT5/src/native/native_carkeep.h#L415): bare: without its matrices (native\_carbend.h)
- [`ck_seen_now(const uint8_t* ls, const ck_job* j)`](../../GT5/src/native/native_carkeep.h#L440)
- [`ck_bends(const ck_job* j)`](../../GT5/src/native/native_carkeep.h#L450): a part native\_carbend.h may take: bent by matrices of its own, and in no other way
- [`ck_morphs(const uint8_t* ls, const ck_job* j)`](../../GT5/src/native/native_carkeep.h#L452): a part between two levels of detail: one shape (op 20's flags 0) and nothing but its number in op 19's block
- [`ck_round(uint8_t* ls, const ck_job* j)`](../../GT5/src/native/native_carkeep.h#L459): the blend factor on a step
- [`ck_box(const nc_call* c, const float* lo, const float* hi, int* whole)`](../../GT5/src/native/native_carkeep.h#L472): The box against the view, in clip space (the tests are linear, so what holds for its corners holds for all of it, also for a box that reaches behind the eye): NC\_BOX\_OFFSCREEN: no pixel of it; NC\_BOX\_INSIDE
- [`ck_records(const uint8_t* ls, const ck_job* j)`](../../GT5/src/native/native_carkeep.h#L495): op 43's records: a count, then at +16 the quads, four corners (x y z -) of 16 bytes each, where the batch's matrix puts the car
- [`ck_set(uint64_t k0)`](../../GT5/src/native/native_carkeep.h#L552): the table
- [`ck_find(uint64_t k0, uint64_t k1, ck_ent* out)`](../../GT5/src/native/native_carkeep.h#L554): 1: \*out is the kept batch, and its piece stays as it is for the next CK\_AGE pictures
- [`ck_put(const ck_ent* n)`](../../GT5/src/native/native_carkeep.h#L573)
- [`ck_alloc(int ring, uint32_t size, uint64_t k0, uint32_t* at, uint32_t* piece, uint32_t* gen)`](../../GT5/src/native/native_carkeep.h#L587): size bytes of the memory, on pages of their own (the walker's write tracking counts pages). ring: 0 for what stays, 1 for a few pictures
- [`ck_test_ring(int skip, int still, int every, int many, int busy, uint32_t kb0, uint32_t kb1, ...)`](../../GT5/src/native/native_carkeep.h#L663): The small ring over many pictures: up to `still` parts draw from the same block for as long as they may
- [`ck_hole_make(uint8_t* ls, uint32_t b, uint32_t hsize, const ck_ent* e, uint32_t ntri, uint32_t rule, ...)`](../../GT5/src/native/native_carkeep.h#L811): The draw (or, ntri 0, nothing) into the hole: built where the car's data was, sent the way the job's writer does
- [`ck_hole(spu_context* ctx, uint32_t base, const ck_job* j, const ck_ent* e, uint32_t ntri, ...)`](../../GT5/src/native/native_carkeep.h#L826)
- [`ck_hole_words(const ck_ent* e)`](../../GT5/src/native/native_carkeep.h#L838)
- [`ck_akey(const uint8_t* ls, const ck_job* j, uint64_t* a0, uint64_t* a1, int bare)`](../../GT5/src/native/native_carkeep.h#L843): what the addresses of a batch are: the program, op 4's attribute names, op 19's block, where the pieces from op 7's data on lie and how long they are
- [`ck_addr_put(uint64_t a0, uint64_t a1, const uint64_t k[3], int mor, uint32_t now, uint32_t checked)`](../../GT5/src/native/native_carkeep.h#L864): checked: the picture in which the memory was last compared
- [`ck_found_other(void)`](../../GT5/src/native/native_carkeep.h#L881): the picture of now, not of when the finder began, and never back
- [`ck_before_other(uint32_t checked)`](../../GT5/src/native/native_carkeep.h#L887)
- [`ck_addr_find(uint64_t a0, uint64_t a1, uint64_t k[3], int* mor, uint32_t now, uint32_t* checked)`](../../GT5/src/native/native_carkeep.h#L889): 0 none; 1 \*k is its batch (k\[2\]: and where its matrices lie, if it is bent and that is known); 2 the same, but the memory has to be looked at first. checked: when it was last
- [`ck_addr_same(uint64_t a0, uint64_t a1, uint32_t now)`](../../GT5/src/native/native_carkeep.h#L906)
- [`ck_addr_drop(uint64_t a0, uint64_t a1)`](../../GT5/src/native/native_carkeep.h#L913)
- [`ck_list_len(const ck_job* j)`](../../GT5/src/native/native_carkeep.h#L920)
- [`ck_teach_later(const uint8_t* ls, uint32_t base, const ck_job* j, int mor, uint32_t now)`](../../GT5/src/native/native_carkeep.h#L922): the same for a job that will be kept only when it is through: its addresses while its input is still there
- [`ck_taught(uint64_t k0, uint64_t k1)`](../../GT5/src/native/native_carkeep.h#L928)
- [`ck_teach(const uint8_t* ls, uint32_t base, const ck_job* j, uint64_t k0, uint64_t k1, int mor, ...)`](../../GT5/src/native/native_carkeep.h#L935): a car job at work: from the next picture on its part is known by its addresses
- [`ck_ready(uint32_t op7, uint32_t now)`](../../GT5/src/native/native_carkeep.h#L949): for the kept scene (rsx\_scene.h), by the address of a part's op 7 data, which is 16 bytes into its record in the model
- [`ck_scene_part(uint32_t record_ea)`](../../GT5/src/native/native_carkeep.h#L957): 1: the part with this record was drawn whole from kept memory a moment ago, so its place will hold its whole draw. Never for a part with matrices of its own (op 25)
- [`ck_scene_pose(uint32_t record_ea, uint32_t table_ea)`](../../GT5/src/native/native_carkeep.h#L966): The same question with the matrix table of this picture (+0x10 of the model's head): 0 no; 1 a part without matrices of its own
- [`ck_face_make(ck_ent* e, const uint8_t* ls, uint32_t pos, const uint16_t* list, uint32_t ntri, ...)`](../../GT5/src/native/native_carkeep.h#L976): The job draws nothing when it drops every triangle of a part, and most often because all of them face away: the far side of a car.
- [`ck_faces_away(const nc_call* c, const ck_ent* e)`](../../GT5/src/native/native_carkeep.h#L1006): 1: the job would drop every triangle for facing away (its rule: twice the area on the screen above 0, below it with the flip)
- [`ck_whole_find(uint32_t op7, uint32_t pose, int make)`](../../GT5/src/native/native_carkeep.h#L1032): What was drawn whole from kept memory: for a part that is kept somewhere else, too, and isn't drawn this way any more. By the address of its op 7 data and its pose's number. at
- [`ck_whole_what(const uint32_t src[CK_SPOTS])`](../../GT5/src/native/native_carkeep.h#L1047): never 0
- [`ck_whole_drop(uint32_t op7, uint32_t pose)`](../../GT5/src/native/native_carkeep.h#L1055): the memory of a part isn't what it was: unknown until a job that has looked says what it is
- [`ck_whole_bit(uint32_t shape)`](../../GT5/src/native/native_carkeep.h#L1064): Which of its shapes a part is drawn in, as a bit of at: an entry of its list of levels holds up to five of them, each with fewer of the entry's vertices and triangles, one a level
- [`ck_whole_shape(const uint8_t* ls, uint32_t head)`](../../GT5/src/native/native_carkeep.h#L1065)
- [`ck_whole_has(uint32_t op7, uint32_t pose, uint32_t shape)`](../../GT5/src/native/native_carkeep.h#L1067): 0: the scene doesn't know the part in this shape yet, so whoever draws it compares the memory now and says so (ck\_whole\_put with src)
- [`ck_whole_put(uint32_t op7, uint32_t pose, uint32_t shape, const ck_ent* e, uint32_t now, ...)`](../../GT5/src/native/native_carkeep.h#L1078): src: eight places of its mesh, k its batch, when the caller knows them and has compared the memory in this picture, else NULL: then no shape is new
- [`ck_scene_number(uint32_t record_ea, uint32_t table_ea, uint32_t shape, float box[6], uint32_t* what)`](../../GT5/src/native/native_carkeep.h#L1096)
- [`ck_move_find(uint32_t op7, uint32_t pose, uint32_t shape, int make)`](../../GT5/src/native/native_carkeep.h#L1114): The same for a part whose vertices are other ones in every picture (rsx\_kept.h, moving). Taught by ck\_early, when it has drawn such a part and compared its memory.
- [`ck_move_has(uint32_t op7, uint32_t pose, uint32_t shape, const uint64_t* k)`](../../GT5/src/native/native_carkeep.h#L1129)
- [`ck_move_put(uint32_t op7, uint32_t pose, uint32_t shape, const uint32_t* src, const uint64_t* k, ...)`](../../GT5/src/native/native_carkeep.h#L1138)
- [`ck_scene_moving(uint32_t record_ea, uint32_t table_ea, uint32_t shape, float t, float box[6], ...)`](../../GT5/src/native/native_carkeep.h#L1150)
- [`ck_scene_touch(uint32_t main_offset)`](../../GT5/src/native/native_carkeep.h#L1179): somebody else draws from there: it stays for the next pictures. 0: too late
- [`ck_draw(uint8_t* ls, uint32_t place, uint32_t hsize, const uint8_t* v, uint32_t view, ...)`](../../GT5/src/native/native_carkeep.h#L1182): the end of both ways: the box against the pass, the occluders, and the finished draw (or nothing) at `place` in local store. v: what belongs to the picture, at view, bmat, quads in it. 0
- [`ck_pkey(const uint8_t* ls, uint32_t head, uint32_t item, uint32_t frame, uint64_t* p0, ...)`](../../GT5/src/native/native_carkeep.h#L1215): A part as w018C3A80's own function for one part (0x41A0) gets it, before anything is done
- [`ck_pkey_pose(uint64_t* p0, uint64_t* p1, uint32_t id)`](../../GT5/src/native/native_carkeep.h#L1228)
- [`ck_part(uint8_t* ls, uint32_t head, uint32_t item, uint32_t frame, uint32_t place)`](../../GT5/src/native/native_carkeep.h#L1230): the bytes to send from `place` to the part's place in the commands; 0: the function has to run
- [`ck_early(uint8_t* ls, uint32_t block, uint32_t block_ea, uint32_t place, uint32_t place_ea, ...)`](../../GT5/src/native/native_carkeep.h#L1268)
- [`ck_list_again(spu_context* ctx)`](../../GT5/src/native/native_carkeep.h#L1634): A part with occluders in its way comes past two such routines, 0xF6C0 (ck\_list) and then 0xAB00
- [`ck_list_none(spu_context* ctx, uint32_t list, uint32_t line)`](../../GT5/src/native/native_carkeep.h#L1644): The job's own cull is through (list, line: its r3 and r4), and nothing of the part is left: it is behind something, or behind the camera, or turned away.

## native_carmorph.h

[GT5/src/native/native\_carmorph.h](../../GT5/src/native/native_carmorph.h), 253 lines

Car parts between two levels of detail, for GT5\_CAR\_KEEP (part of native\_carkeep.h).

- [`ck_mor_open(void)`](../../GT5/src/native/native_carmorph.h#L47)
- [`ck_mor_find(uint64_t k0, uint64_t k1, int make, uint32_t now)`](../../GT5/src/native/native_carmorph.h#L49): locked when not NULL
- [`ck_mor_there(uint32_t piece, uint32_t gen, uint32_t now)`](../../GT5/src/native/native_carmorph.h#L68): an end's memory: still the same? (then it stays for the next CK\_AGE pictures)
- [`ck_mor_check(ck_mor* m, uint32_t now)`](../../GT5/src/native/native_carmorph.h#L74)
- [`ck_mor_over(const ck_mor* m)`](../../GT5/src/native/native_carmorph.h#L84)
- [`ck_mor_want(ck_mor* m, float t, uint32_t now, uint32_t wait)`](../../GT5/src/native/native_carmorph.h#L86): the ordinary job is about to run with this t: is its block wanted as an end? wait: the first one so many pictures after the part was seen first
- [`ck_mor_slides(ck_mor* m, const uint8_t* a, const uint8_t* b, uint32_t n, uint32_t st)`](../../GT5/src/native/native_carmorph.h#L98): what of a vertex isn't the same in a and b (n vertices of st bytes), and which vertices: the list has room for them
- [`ck_mor_put(uint64_t k0, uint64_t k1, const ck_ent* e, float t, const ck_attr* at, uint32_t nattr, ...)`](../../GT5/src/native/native_carmorph.h#L108)
- [`ck_be4(const uint8_t* p)`](../../GT5/src/native/native_carmorph.h#L142): a + f (b - a) for what slides, into a copy of a
- [`ck_mor_blend(uint8_t* out, const uint8_t* a, const uint8_t* b, const ck_mor* m, float f, uint32_t st, ...)`](../../GT5/src/native/native_carmorph.h#L143)
- [`ck_mor_take(uint64_t k0, uint64_t k1, float t, ck_ent* out, uint32_t now)`](../../GT5/src/native/native_carmorph.h#L208): 1: \*out is the part at this t

## native_carpose.h

[GT5/src/native/native\_carpose.h](../../GT5/src/native/native_carpose.h), 221 lines

Car parts with matrices of their own, for GT5\_CAR\_KEEP (part of native\_carkeep.h).

- [`ck_pose_open(void)`](../../GT5/src/native/native_carpose.h#L31)
- [`ck_snap(uint8_t* out, const uint8_t* m, uint32_t bytes)`](../../GT5/src/native/native_carpose.h#L34): bytes: a multiple of 16; big-endian floats. What is a hair off 0, 1 or -1 is that
- [`ck_same_pose(const uint8_t* a, const uint8_t* b, uint32_t bytes)`](../../GT5/src/native/native_carpose.h#L46): 1: no value more than a hair apart (a value that is no number is never the same)
- [`ck_posed_find(uint32_t op7, int make, uint32_t now)`](../../GT5/src/native/native_carpose.h#L58): locked when not NULL
- [`ck_table_ok(uint32_t table, uint32_t bytes)`](../../GT5/src/native/native_carpose.h#L78)
- [`ck_pose_at(uint32_t op7, uint32_t table, uint32_t now, int ready, int* known)`](../../GT5/src/native/native_carpose.h#L82): The pose of this part in the table: its number, 0: none that is kept. known: 0 if the part has no matrices of its own, as far as is known. ready
- [`ck_pose_take(uint32_t op7, uint8_t* m, uint32_t n, uint32_t now)`](../../GT5/src/native/native_carpose.h#L104): m: a part's matrices, gathered for its job. The same as a pose that is known but for a hair: they become that pose's
- [`ck_pose_teach(uint32_t op7, const uint16_t* at, const uint16_t* many, uint32_t runs, const uint8_t* m, ...)`](../../GT5/src/native/native_carpose.h#L112): There is a kept draw of this part in this pose: where its matrices lie in the table, and the pose. Its number, 0: not to be remembered
- [`ck_pose_ready(uint32_t op7, uint32_t id, uint32_t now)`](../../GT5/src/native/native_carpose.h#L138): the part was drawn whole from kept memory in this pose
- [`ck_looking(uint32_t now)`](../../GT5/src/native/native_carpose.h#L159)
- [`ck_look_at(uint32_t op7, uint32_t table)`](../../GT5/src/native/native_carpose.h#L160)
- [`ck_scene_look(uint32_t record_ea, uint32_t table_ea, uint32_t shape, uint32_t number, uint32_t car)`](../../GT5/src/native/native_carpose.h#L161)
- [`ck_look_get(uint32_t op7, uint32_t table, uint32_t now, ck_look* l)`](../../GT5/src/native/native_carpose.h#L179): In front of the car job. 1: this part is looked at, \*l what was answered for it in this picture
- [`ck_look_send(uint32_t prog, const ck_look* l)`](../../GT5/src/native/native_carpose.h#L185)
- [`ck_look_take(uint32_t prog, uint32_t now, ck_look* l)`](../../GT5/src/native/native_carpose.h#L190)
- [`ck_pose_holds(uint32_t op7, uint32_t id, const uint8_t* m, uint32_t n, uint32_t now, uint32_t* which, ...)`](../../GT5/src/native/native_carpose.h#L198): m: the n matrices a job got. 1: they are that pose, as ck\_pose\_at compares; 0: they aren't, \*which the first; -1: that pose isn't kept any more
- [`ck_pose_drop(uint32_t op7)`](../../GT5/src/native/native_carpose.h#L212): something without matrices of its own lies there now

## native_carrec.h

[GT5/src/native/native\_carrec.h](../../GT5/src/native/native_carrec.h), 140 lines

GT5\_CAR\_REC=\<file\>: whole pictures' car jobs written to a file (part of native\_w018CAD00.c). For development: what a race's car parts are made of, and the same jobs again outside the game.

Once a race's worth of car jobs comes (GT5\_CAR\_REC\_MIN a picture, default 150) every GT5\_CAR\_REC\_S seconds (default 10) all jobs of three pictures' time are noted, GT5\_CAR\_REC\_N times (default 10): the job's input as it lies in local store (the gathered pieces and the list that says where each came from) and the job's own block. Pictures are counted by the graphics side, so three of them hold two built ones whole. About 18 KB a job, 10-40 MB a time, kept in memory and written between the times by a thread of its own. The jobs themselves run as always. Off (the default): one test a job.

In the log: `[car-rec]`

- [`cr_us(void)`](../../GT5/src/native/native_carrec.h#L34)
- [`cr_write(void)`](../../GT5/src/native/native_carrec.h#L62)
- [`cr_writer(LPVOID p)`](../../GT5/src/native/native_carrec.h#L80)

## native_carstore.h

[GT5/src/native/native\_carstore.h](../../GT5/src/native/native_carstore.h), 212 lines

Where the finished car parts lie (part of native\_carkeep.h; the memory is rsx\_kept.h's).

It was a ring of six pieces of 16 MB, and a piece was given away whole. A race with 16 cars around the player's fills them within a minute; then the next piece always held something that is drawn, so nothing could be kept any more, and every part that was new from then on was made again in every picture of the race (25 Dec 2026, 2.11, High Speed Ring: 57,000 to 165,000 times in 5 s; up to nine tenths of all car jobs).

Now each part has pages of its own, a hand goes round, and what nobody drew for a while makes room, part by part. The memory grows by 16 MB at a time, up to what the PC has room for (GT5\_CAR\_STORE=\<MB\> says otherwise; 0: the ring as it was).

In the log: `[car-store]`

- [`ck_count(uint64_t k0, uint32_t bytes, uint32_t now)`](../../GT5/src/native/native_carstore.h#L32)
- [`ck_count_say(uint32_t now)`](../../GT5/src/native/native_carstore.h#L43)
- [`ck_used_of(uint32_t piece)`](../../GT5/src/native/native_carstore.h#L57)
- [`ck_gen_of(uint32_t piece)`](../../GT5/src/native/native_carstore.h#L58)
- [`ck_use(uint32_t piece, uint32_t now)`](../../GT5/src/native/native_carstore.h#L60): a piece is used in picture `now` (never back to an earlier one, whoever comes late). 0: it was given away
- [`ck_use_at(uint32_t at, uint32_t now)`](../../GT5/src/native/native_carstore.h#L68): the scene draws from there (an address in the memory): the block stays for the next pictures. 0: it is gone
- [`ck_old(const ck_page* b, uint32_t used, uint32_t now, uint32_t age)`](../../GT5/src/native/native_carstore.h#L83): ---- all below: under g\_ck\_mem\_lock
- [`ck_lay(uint32_t p, uint32_t len)`](../../GT5/src/native/native_carstore.h#L84)
- [`ck_free_block(uint32_t p, uint32_t len)`](../../GT5/src/native/native_carstore.h#L89)
- [`ck_clear(uint32_t from, uint32_t to, uint32_t now, uint32_t age)`](../../GT5/src/native/native_carstore.h#L96): \[from, to), whole blocks that nobody used lately, becomes free. 0: one of them has just been used; it goes on until that ends
- [`ck_take(uint32_t n, uint32_t now, uint32_t age, uint32_t most, uint32_t* at)`](../../GT5/src/native/native_carstore.h#L110): n pages in a row from the hand on that are free or that nobody used for `age` pictures; looks at `most` blocks
- [`ck_grow(uint32_t now)`](../../GT5/src/native/native_carstore.h#L137)
- [`ck_store_new(uint32_t size, uint64_t k0, uint32_t now, uint32_t* at, uint32_t* piece, uint32_t* gen)`](../../GT5/src/native/native_carstore.h#L148): size bytes for a part with this key; \*piece, \*gen: what it is known by
- [`gt5_setting_int(const char* key, int unset)`](../../GT5/src/native/native_carstore.h#L173)

## native_common.h

[GT5/src/native/native\_common.h](../../GT5/src/native/native_common.h), 272 lines

Shared by the native\_\<image\>.c files: register and local-store access as \_\_m128i, the float pieces, and the rules they rest on.

Included after the job's spu\_recomp.h, spu\_helpers.h, spu\_context.h and native\_geo.h. Everything is static.

In the log: `[native-geo]`

- [`n4_bswap(__m128i x)`](../../GT5/src/native/native_common.h#L58)
- [`n4_g(const spu_context* ctx, int n)`](../../GT5/src/native/native_common.h#L62): register n of the context
- [`n4_p(spu_context* ctx, int n, __m128i v)`](../../GT5/src/native/native_common.h#L63)
- [`n4_g0(const spu_context* ctx, int n)`](../../GT5/src/native/native_common.h#L64): preferred word
- [`n4_lq(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_common.h#L66): quadword load / store, as lqd/lqx/stqd do: the address masked to the 16-byte line
- [`n4_sq(uint8_t* ls, uint32_t a, __m128i v)`](../../GT5/src/native/native_common.h#L67)
- [`n4_from(u128 v)`](../../GT5/src/native/native_common.h#L68)
- [`n4_to(__m128i v)`](../../GT5/src/native/native_common.h#L69)
- [`n4_splat(uint32_t w)`](../../GT5/src/native/native_common.h#L70)
- [`n4_f(__m128i x)`](../../GT5/src/native/native_common.h#L79)
- [`n4_i(__m128 x)`](../../GT5/src/native/native_common.h#L80)
- [`n4_mul(__m128i a, __m128i b)`](../../GT5/src/native/native_common.h#L81)
- [`n4_add(__m128i a, __m128i b)`](../../GT5/src/native/native_common.h#L82)
- [`n4_sub(__m128i a, __m128i b)`](../../GT5/src/native/native_common.h#L83)
- [`n4_fmadd(__m128i a, __m128i b, __m128i c)`](../../GT5/src/native/native_common.h#L84)
- [`n4_flush(__m128i t)`](../../GT5/src/native/native_common.h#L86)
- [`n4_flush(__m128i t)`](../../GT5/src/native/native_common.h#L88)
- [`n4_flush(__m128i t)`](../../GT5/src/native/native_common.h#L90)
- [`n4_chk(__m128i acc, __m128i t)`](../../GT5/src/native/native_common.h#L93): the range check: acc = max(acc, \|t\|) as integers
- [`n4_chk_bad(__m128i acc)`](../../GT5/src/native/native_common.h#L94)
- [`n4_exp255(__m128i x)`](../../GT5/src/native/native_common.h#L101): any lane with exponent 255 (what the host reads as Inf or NaN)?
- [`n4_frsqest_fr(__m128i x, __m128i* fr)`](../../GT5/src/native/native_common.h#L109): frsqest, every lane, exact (integer work on the bit fields, as spu\_frsqest): the table lookups as four scalar loads in place of the helper's eight permutes and seven blends.
- [`n4_frsqest(__m128i x)`](../../GT5/src/native/native_common.h#L122)
- [`n4_fi(__m128i a, __m128i est)`](../../GT5/src/native/native_common.h#L126): fi(a, est), every lane, exact: spu\_fi's formula. The one multiply, (est & 0x3FF) \* (a & 0x7FFFF) (below 2^29), is done as two 32x32-\>64 multiplies of the even and the odd lanes
- [`align(16)`](../../GT5/src/native/native_common.h#L144)
- [`n4_rotqby(__m128i x, uint32_t sh)`](../../GT5/src/native/native_common.h#L148)
- [`n4x_fm(__m128i a, __m128i b)`](../../GT5/src/native/native_common.h#L175): lanes outside the host float range, exactly Two tools, both exact for every bit pattern (they give what spu\_fm / spu\_fma / spu\_fa give): n4x\_fm / n4x\_fma / n4x\_fa: the runtime's own helpers on \_\_m128i.
- [`n4x_fa(__m128i a, __m128i b)`](../../GT5/src/native/native_common.h#L176)
- [`n4x_fma(__m128i a, __m128i b, __m128i c)`](../../GT5/src/native/native_common.h#L177)
- [`n4x_wide(__m128i x)`](../../GT5/src/native/native_common.h#L179): sign-extended and moved up 29 bits: sign at bit 63 (bits 60-62 are copies of it, masked off),
- [`n4x_round_pos(__m256d d, __m256i* keep)`](../../GT5/src/native/native_common.h#L187): d \>= 0 as the SPU would leave it, still a double; \*keep = the lanes that are not +0
- [`n4x_narrow_pos(__m256d r, __m256i keep)`](../../GT5/src/native/native_common.h#L198): the bits of such a value as a single: moved down 29 bits and rebiased; 0 where it is +0
- [`n4x_sumsq(__m128i v)`](../../GT5/src/native/native_common.h#L208)
- [`n4_compare(spu_context* ctx, const char* image, unsigned addr, SPU_SV void (*native)(spu_context*), ...)`](../../GT5/src/native/native_common.h#L235)

## native_fma.h

[GT5/src/native/native\_fma.h](../../GT5/src/native/native_fma.h), 55 lines

The fused multiply-adds of the sound natives (native\_mixer.c, native\_jFE031AF6.c, native\_jEB79FDFC.c) in a build without FMA (GT5\_CPU=avx or sse42). With FMA (the avx2 and avx-fma builds) this header adds nothing: the intrinsics stay the instructions, as before.

- [`nf_fmadd_ps(__m128 a, __m128 b, __m128 c)`](../../GT5/src/native/native_fma.h#L23): a\*b + c
- [`nf_sign_ps(void)`](../../GT5/src/native/native_fma.h#L33)
- [`nf_fmsub_ps(__m128 a, __m128 b, __m128 c)`](../../GT5/src/native/native_fma.h#L34): a\*b - c
- [`nf_fnmadd_ps(__m128 a, __m128 b, __m128 c)`](../../GT5/src/native/native_fma.h#L35): -(a\*b) + c
- [`nf_fmadd_ss(__m128 a, __m128 b, __m128 c)`](../../GT5/src/native/native_fma.h#L37): word 0: a\*b + c; words 1-3: a's
- [`nf_fnmadd_ss(__m128 a, __m128 b, __m128 c)`](../../GT5/src/native/native_fma.h#L41): -(a\*b) + c
- [`nf_fmadd_pd(__m128d a, __m128d b, __m128d c)`](../../GT5/src/native/native_fma.h#L42)

## native_geo.h

[GT5/src/native/native\_geo.h](../../GT5/src/native/native_geo.h), 53 lines

The one switch shared by the native x86 replacements of lifted SPU functions in GT5's worker job images (native\_w01606C00.c, native\_w0163C080.c, ...).

GT5\_NATIVE\_GEO, read once from the environment: 0 lifted code only 1 native replacements (default) 2 run both, compare every register, pc and local store, log "\[native-geo\] MISMATCH \<image\>:\<addr\> ..." and keep the lifted result (slow: debugging)

This header and native\_geo\_switch.c include no spu\_recomp.h, so one copy serves every image. Compile native\_geo\_switch.c ONCE per program (the copies in the natives' folders are identical).

In the log: `[native-geo]`

## native_geo_switch.c

[GT5/src/native/native\_geo\_switch.c](../../GT5/src/native/native_geo_switch.c), 104 lines

GT5\_NATIVE\_GEO, the switch of the native SPU replacements (native\_geo.h). Includes no spu\_recomp.h: compile it once, whatever number of images have native files.

Settings: `GT5_NATIVE_GEO`

In the log: `[native-geo]`, `[native-geo-stat]`

- [`native_geo_compared(void)`](../../GT5/src/native/native_geo_switch.c#L27)
- [`native_geo_stat_thread(LPVOID p)`](../../GT5/src/native/native_geo_switch.c#L45)
- [`native_geo_dump(const char* name, const void* gpr, unsigned gpr_bytes, const void* ls, unsigned ls_bytes)`](../../GT5/src/native/native_geo_switch.c#L70): GT5\_NATIVE\_GEO\_DUMP=\<folder\>: real inputs of calls a native function left to the lifted one, for the test harness: \<folder\>\\\<name\>\_\<n\>.bin = the 128 registers, then the whole local store.
- [`native_geo_mismatch(const char* image, unsigned addr, const char* detail)`](../../GT5/src/native/native_geo_switch.c#L96)

## native_grass.c

[GT5/src/native/native\_grass.c](../../GT5/src/native/native_grass.c), 539 lines

The grass job (w0163C080; w017A5980 in the 2.xx versions, native\_grass\_2xx.c), one page of tufts at a time: hooked at the head of the loop over a page's tufts, it does the page and goes on after the drawing.

In the log: `[grass]`

- [`ng_init(void)`](../../GT5/src/native/native_grass.c#L96)
- [`ng_w(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_grass.c#L112)
- [`ng_fl(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_grass.c#L113)
- [`ng_sw(uint8_t* ls, uint32_t a, uint32_t v)`](../../GT5/src/native/native_grass.c#L114)
- [`ng_1(float f)`](../../GT5/src/native/native_grass.c#L115)
- [`ng_rsqrt(__m256 v)`](../../GT5/src/native/native_grass.c#L117): 1 / sqrt(v), good to the last bit or two
- [`ng_dot(__m256 ax, __m256 ay, __m256 az, __m256 bx, __m256 by, __m256 bz)`](../../GT5/src/native/native_grass.c#L122)
- [`ng_sincos(__m256 x, __m256* s, __m256* c)`](../../GT5/src/native/native_grass.c#L127): sin and cos of any angle the job meets (the job's own polynomials)
- [`ng_transpose(__m256i r[8])`](../../GT5/src/native/native_grass.c#L142): eight records of 32 bytes: word k of all eight in r\[k\]
- [`ng_quads(__m128i* out, __m256 a, __m256 b, __m256 c, __m256 d)`](../../GT5/src/native/native_grass.c#L152): four arrays of eight words -\> eight quadwords as the local store has them
- [`ng_look(const uint8_t* ls, uint32_t page, uint32_t blk, uint32_t count, ng_work* w)`](../../GT5/src/native/native_grass.c#L166): The page's tufts that can be seen, eight at a time, into the work space. Returns how many.
- [`ng_shape(const uint8_t* ls, uint32_t blk, uint32_t wind, uint32_t n, float t, ng_work* w, ...)`](../../GT5/src/native/native_grass.c#L219): The seen tufts' four corners, normal and tangent, colour, and their distance as a sort key.
- [`ng_sort(ng_work* w, uint32_t n)`](../../GT5/src/native/native_grass.c#L388): near to far (stable), by the 24-bit keys
- [`ng_vertex(spu_context* ctx, uint32_t list, __m128i pos, __m128i uv, __m128i nt0, __m128i nt1)`](../../GT5/src/native/native_grass.c#L406): the vertex that fills the list's buffer, or any while the list is nearly full: the game's own routine
- [`ng_poke(spu_context* ctx)`](../../GT5/src/native/native_grass.c#L422)
- [`ng_page(spu_context* ctx, uint32_t* looked, uint32_t* shown)`](../../GT5/src/native/native_grass.c#L439): The page. 1: done; 0: nothing was changed, the game's code is to do it.
- [`ng_log(void)`](../../GT5/src/native/native_grass.c#L512)
- [`NG_NATIVE_SV(spu_context* ctx)`](../../GT5/src/native/native_grass.c#L521)

## native_grass_2xx.c

[GT5/src/native/native\_grass\_2xx.c](../../GT5/src/native/native_grass_2xx.c), 18 lines

native\_grass.c for the grass job of 2.01, 2.11 and 2.17 (w017A5980): the same job at other addresses and in other registers, with one thing more: right beside a car the grass is pushed away and down.

## native_j5DA19516.c

[GT5/src/native/native\_j5DA19516.c](../../GT5/src/native/native_j5DA19516.c), 212 lines

The two filters of GT5's echo job (socedly, lifted image j5DA19516, the same program in every version of the game) as native code. The echo keeps its delay lines at half the sampling rate: 0x21B8 takes the sound down to it, 0x59B8 brings the delayed one back up, once each for five channels. That was nine tenths of the job, and the job runs twice in every block of 5.3 ms: 1.1 ms of it on a Steam Deck (AlexWooz's logs, GitHub \#44).

In the log: `[native-snd]`

- [`dl_be(const uint8_t* p)`](../../GT5/src/native/native_j5DA19516.c#L40)
- [`dl_be32(const uint8_t* p)`](../../GT5/src/native/native_j5DA19516.c#L44)
- [`dl_put(uint8_t* p, __m128 v)`](../../GT5/src/native/native_j5DA19516.c#L45): + 0: a zero is +0, as the SPU has it (round toward zero)
- [`dl_mag(__m128i acc, __m128i v)`](../../GT5/src/native/native_j5DA19516.c#L49)
- [`dl_apart(uint32_t a, uint32_t n, uint32_t b, uint32_t m)`](../../GT5/src/native/native_j5DA19516.c#L50)
- [`dl_filter(const uint8_t* ls, const uint8_t* ring, uint32_t pos, const float* u, uint32_t n, ...)`](../../GT5/src/native/native_j5DA19516.c#L53): F(-1), F(0), ... F(n - 2) of the ring before and the n new samples u\[0..n), n a multiple of 16; 0: a number out of range
- [`dl_ring(const uint8_t* ls, uint8_t* ring, uint32_t pos, const float* u, uint32_t n)`](../../GT5/src/native/native_j5DA19516.c#L94): the ring as the game's code leaves it: the last 16 samples' products
- [`dl_down(spu_context* ctx)`](../../GT5/src/native/native_j5DA19516.c#L106): down: state r125 { pos, ring }, in r124, out r123; the outputs wanted at 0x50 of the frame, those done at 0x40
- [`dl_up(spu_context* ctx)`](../../GT5/src/native/native_j5DA19516.c#L130): up: state r122 (its second ring, 1040 bytes in), in r123, out r125; the samples wanted at 0x130, those done at 0x120; r124 is the zero that goes between them
- [`gt5_j5DA19516_spu_func_000022D0_sv(spu_context* ctx)`](../../GT5/src/native/native_j5DA19516.c#L200)
- [`gt5_j5DA19516_spu_func_00005AD8_sv(spu_context* ctx)`](../../GT5/src/native/native_j5DA19516.c#L206)

## native_j75BFE68A.c

[GT5/src/native/native\_j75BFE68A.c](../../GT5/src/native/native_j75BFE68A.c), 21 lines

The job manager of GT5's job lists (j75BFE68A, the same program in every version of the game), its claim: "which job is next?" (0x23A8, the loop's head at 0x23BC; r52 the list's header, r54 twice the SPU's number, r6 the way back). For the car jobs' list the port is asked first (src/gt5\_carahead.cpp): it can take a car job from behind a wait that is still closed. Without an answer, and for every other list, the program's own claim goes on, from its start: nothing was changed for it but its note of the last entries it read (0x14A0 = 0: read them anew). GT5\_CAR\_AHEAD=0: one test and the lifted function.

- [`gt5_j75BFE68A_spu_func_000023BC_sv(spu_context* ctx)`](../../GT5/src/native/native_j75BFE68A.c#L16)

## native_jEB79FDFC.c

[GT5/src/native/native\_jEB79FDFC.c](../../GT5/src/native/native_jEB79FDFC.c), 375 lines

Native x86 fast paths for the FFT loops of GT5's EQ / loudness SPU job (socepdideq, lifted image jEB79FDFC). native\_snd.h has the scheme, the float rules and the GT5\_NATIVE\_SND switch.

Build: the game's flags for this job (GT5 CMakeLists.txt), i.e. the default sound-module flags plus SPU\_X86\_FAST\_DOUBLE, and the hooked wiring (natives.txt): -O2 /w /GS- -mavx2 -mfma -ffp-contract=off -DSPU\_X86\_RZ\_ALWAYS=1 -DSPU\_X86\_FAST\_DOUBLE=1 -DSPU\_USE\_DISPATCH\_MT -DNATIVE\_HOOKED Include directories: this job's folder, ps3recomp's runtime/spu, this file's folder. The fast blocks reproduce the job's doubles AS BUILT WITH SPU\_X86\_FAST\_DOUBLE (below); a job built without it rounds its doubles to nearest and these functions would not match it, so this file refuses to build without the macro.

- [`ns_streams_rng(const spu_context* ctx, ns_range* r, uint32_t n, uint32_t bytes_per_pass, int ra, int rb, ...)`](../../GT5/src/native/native_jEB79FDFC.c#L41): GT5\_NATIVE\_SND=2 (native\_snd.c): the lines a lifted loop stores to: up to four streams of `bytes_per_pass` bytes a pass for `n` passes, each starting at word 0 of the register named (-1 = no stream)
- [`ns_tw_init(ns_tw* t, u128 w, u128 alpha, u128 beta, u128 mask)`](../../GT5/src/native/native_jEB79FDFC.c#L53)
- [`ns_tw_step(ns_tw* t, __m128d* wn)`](../../GT5/src/native/native_jEB79FDFC.c#L60): c, s of this pass and the next w; 0 when the pass has to be left to the lifted code
- [`ns_fast_00003C6C(spu_context* ctx)`](../../GT5/src/native/native_jEB79FDFC.c#L77): 0x3C6C: forward FFT, the stages after the first; in place on four streams. A = LS\[r19\] (2 lines) B = LS\[r17\] C = LS\[r20\] D = LS\[r18\] C' = C + D A' = A + B D' = (C-D)\*c - (A-B)\*s B' = (A-B)\*c + (C-D)\*s twiddle w = r21 ...
- [`ns_ranges_00003C6C(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jEB79FDFC.c#L124)
- [`ns_fast_00003ADC(spu_context* ctx)`](../../GT5/src/native/native_jEB79FDFC.c#L137): 0x3ADC: forward FFT, first stage: reads two streams (r17 forwards 4 lines a pass, r18 backwards), writes four (r22, r21, r20, r23, 2 lines a pass each).
- [`ns_ranges_00003ADC(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jEB79FDFC.c#L184)
- [`ns_fast_00004158(spu_context* ctx)`](../../GT5/src/native/native_jEB79FDFC.c#L196): 0x4158: inverse FFT, the stages after the first; in place on two streams, 4 lines a pass each. U = LS\[r18 .. +0x30\] V = LS\[r17 ..
- [`ns_ranges_00004158(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jEB79FDFC.c#L237)
- [`ns_fast_00004008(spu_context* ctx)`](../../GT5/src/native/native_jEB79FDFC.c#L250): 0x4008: inverse FFT, first stage: reads two streams (r15, r14, 2 lines a pass), writes two (r12, r11, 4 lines a pass). d = LS\[r15\] - LS\[r14\] (two lines) LS\[r12\] = LS\[r15\] + LS\[r14\] (2 lines)
- [`ns_ranges_00004008(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jEB79FDFC.c#L289)
- [`ns_fast_00003D80(spu_context* ctx)`](../../GT5/src/native/native_jEB79FDFC.c#L299): 0x3D80: forward FFT, last stage (no twiddle): pairs of 2 lines, in place. LS\[r9+0x20\] = LS\[r9\] - LS\[r9+0x20\] LS\[r9+0x30\] = LS\[r9+0x10\] - LS\[r9+0x30\] LS\[r9\] = LS\[r9\] + LS\[r9+0x20\] LS\[r9+0x10\] = LS\[r9+0x10\] + LS\[r9+0x30\] ...
- [`ns_ranges_00003D80(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jEB79FDFC.c#L328)
- [`ns_fast_000043C0(spu_context* ctx)`](../../GT5/src/native/native_jEB79FDFC.c#L338): 0x43C0: inverse FFT, the final scale by 1/N: 4 lines a pass, in place, LS\[r6 ..\] \*= r7 (fm), r8 passes. Carried: r6 r8.
- [`ns_ranges_000043C0(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jEB79FDFC.c#L365)

## native_jFE031AF6.c

[GT5/src/native/native\_jFE031AF6.c](../../GT5/src/native/native_jFE031AF6.c), 303 lines

Native x86 fast paths for the hot loops of GT5's reverb SPU job (socetverb, lifted image jFE031AF6). native\_snd.h has the scheme, the float rules and the GT5\_NATIVE\_SND switch.

Build: the game's flags for this job (the default sound-module flags, GT5 CMakeLists.txt) and the hooked wiring (natives.txt): -O2 /w /GS- -mavx2 -mfma -ffp-contract=off -DSPU\_X86\_RZ\_ALWAYS=1 -DSPU\_USE\_DISPATCH\_MT -DNATIVE\_HOOKED Include directories: this job's folder, ps3recomp's runtime/spu, this file's folder.

Each function has its fast block ns\_fast\_\<ADDR\> and ns\_ranges\_\<ADDR\>: the local-store lines the LIFTED function can store to from the entry state, for GT5\_NATIVE\_SND=2 (native\_snd.c); -1 for a state the fast block does not take anyway (then the lifted function runs alone, uncompared).

- [`ns_comb(spu_context* ctx, int rS, int rBuf, int rIn, int rCnt, int rD, int rCtl, int rW, int rG, ...)`](../../GT5/src/native/native_jFE031AF6.c#L44): 0x3720 / 0x3568: comb filter with a one-pole low-pass in the feedback path, a line (4 samples) per pass, in place on the delay line.
- [`ns_lines_rng(const spu_context* ctx, ns_range* r, int rDst, int rCnt)`](../../GT5/src/native/native_jFE031AF6.c#L84): mode 2: a lifted loop that stores one line per pass at LS\[dst\], dst += 16, count passes
- [`ns_fast_00003720(spu_context* ctx)`](../../GT5/src/native/native_jFE031AF6.c#L90): 0x3720: S=r7 buf=r8 in=r9 count=r10 d=r11 ctl=r12 w=r15 g=r16. Carried: r7 r8 r9 r10.
- [`ns_ranges_00003720(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jFE031AF6.c#L91)
- [`ns_fast_00003568(spu_context* ctx)`](../../GT5/src/native/native_jFE031AF6.c#L93): 0x3568: S=r12 buf=r7 in=r8 count=r9 d=r10 ctl=r11 w=r15 g=r16. Carried: r7 r8 r9 r12.
- [`ns_ranges_00003568(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jFE031AF6.c#L94)
- [`ns_biquad(spu_context* ctx, int rIdx, uint32_t in_base, uint32_t out_base, int rA1, int rCtlA, ...)`](../../GT5/src/native/native_jFE031AF6.c#L111): 0x4680 / 0x4840: biquad (direct form I) with an output clamp, a line per pass. F = x\*b0 + x\[n-1\]\*b1 + x\[n-2\]\*b2
- [`ns_fast_00004680(spu_context* ctx)`](../../GT5/src/native/native_jFE031AF6.c#L167): 0x4680: in = LS\[r11 + r30\], out = LS\[r11 + r18\], r11 up to r23; b0=r19 b1=r20 b2=r24 a1=r9 a2=r7; controls r21 r22 r10 r15; bounds lo=r16 hi=r17. Carried: r11 r12 r13.
- [`ns_fast_00004840(spu_context* ctx)`](../../GT5/src/native/native_jFE031AF6.c#L172): 0x4840: in place, LS\[r14 + r15\], r14 up to r23; a1=r10 a2=r7; controls r21 r22 r11 r17; bounds lo=r9 hi=r18. Carried: r12 r13 r14.
- [`ns_biquad_rng(const spu_context* ctx, ns_range* r, int rIdx, uint32_t out_base, int rRec)`](../../GT5/src/native/native_jFE031AF6.c#L178): mode 2: what the lifted biquads store: the output lines, and after the loop four words of the filter's record
- [`ns_ranges_00004680(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jFE031AF6.c#L184)
- [`ns_ranges_00004840(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jFE031AF6.c#L185)
- [`ns_fast_000037D8(spu_context* ctx)`](../../GT5/src/native/native_jFE031AF6.c#L192): 0x37D8: LS\[r8 + r19\] += LS\[r29 + r8 + r10\] (fa), r8 += 16 up to r9. Carried: r8. (adds one comb's output buffer into the sum of the combs)
- [`ns_ranges_000037D8(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jFE031AF6.c#L213)
- [`ns_fast_000038C8(spu_context* ctx)`](../../GT5/src/native/native_jFE031AF6.c#L221): 0x38C8: LS\[r7\] = LS\[r6\] - LS\[r5\] (fs), all three += 16, r8 passes. Carried: r5 r6 r7 r8. (all-pass: delayed sample minus the feed-forward buffer)
- [`ns_ranges_000038C8(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jFE031AF6.c#L242)
- [`ns_fast_00003900(spu_context* ctx)`](../../GT5/src/native/native_jFE031AF6.c#L246): 0x3900: LS\[r5\] = LS\[r5\] \* r12 + LS\[r9\] (fma), both += 16, r10 passes. Carried: r5 r9 r10. (all-pass: the delay line takes delayed \* gain + input)
- [`ns_ranges_00003900(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jFE031AF6.c#L270)
- [`ns_copy(spu_context* ctx, int stat)`](../../GT5/src/native/native_jFE031AF6.c#L275): 0x36F0 / 0x3538: copy r6 lines from LS\[r3\] to LS\[r4\] (a comb's delay-line chunk into the work buffer, before the comb loop rewrites the delay line). Carried: r3 r4 r6. No arithmetic
- [`ns_fast_000036F0(spu_context* ctx)`](../../GT5/src/native/native_jFE031AF6.c#L289)
- [`ns_fast_00003538(spu_context* ctx)`](../../GT5/src/native/native_jFE031AF6.c#L290)
- [`ns_ranges_000036F0(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jFE031AF6.c#L291)
- [`ns_ranges_00003538(const spu_context* ctx, ns_range* r)`](../../GT5/src/native/native_jFE031AF6.c#L292)

## native_mixer.c

[GT5/src/native/native\_mixer.c](../../GT5/src/native/native_mixer.c), 663 lines

Native x86 fast paths for the hot loops of GT5's sound mixer SPU job (socisynth, lifted image jD58063CD). See notes.md for what each loop computes.

Shape of every replacement, and why it is exact:

native(ctx): 1. check the preconditions of the fast block (alignment, loop count, constant tables, no LS wrap, no LS diagnostics armed); 2. run the fast block: it advances the lifted loop by K whole passes and touches ONLY what those K passes leave behind -- the loop-carried SPU registers in ctx-\>gpr\[\] and the local-store words the loop stores; 3. tail-call the ORIGINAL lifted function, which runs the remaining passes (always at least one) and the code after the loop.

Settings: `GT5_NATIVE_MIXER`

In the log: `[native-mixer]`

- [`nm_bswap(__m128i x)`](../../GT5/src/native/native_mixer.c#L80): local store is big-endian; host lane i = SPU word i
- [`nm_ldq(const uint8_t* p)`](../../GT5/src/native/native_mixer.c#L83)
- [`nm_stq(uint8_t* p, __m128 v)`](../../GT5/src/native/native_mixer.c#L84)
- [`nm_reg(u128 a)`](../../GT5/src/native/native_mixer.c#L85)
- [`nm_u128(__m128 v)`](../../GT5/src/native/native_mixer.c#L86)
- [`nm_nonfinite(__m128 v)`](../../GT5/src/native/native_mixer.c#L88): any lane with exponent 255 (infinity or NaN to the host)
- [`nm_diag_armed(void)`](../../GT5/src/native/native_mixer.c#L94): An armed LS diagnostic (SPU\_LS\_WATCH & co.) must see every access: leave those runs to the lifted code. The gates are -1 until the first lifted access settles them.
- [`nm_biquad_inplace(uint8_t* p, uint32_t nq, const __m128 b0, const __m128 b1, const __m128 b2, ...)`](../../GT5/src/native/native_mixer.c#L145): nq whole lines in place at p (16-byte aligned LS address). Returns the lines done; fewer than nq when a line would have produced a non-finite value (that line is left untouched).
- [`nm_biquad_copy(const uint8_t* in, uint8_t* out, uint32_t nq, const __m128 b0, const __m128 b1, ...)`](../../GT5/src/native/native_mixer.c#L176): nq whole lines from in to out (both 16-byte aligned LS addresses, not the same line).
- [`nm_lines(uint32_t span)`](../../GT5/src/native/native_mixer.c#L199): Lines the fast block may take: the loop runs span/4 passes; at least one is left to the lifted function.
- [`nm_fast_00004720(spu_context* ctx)`](../../GT5/src/native/native_mixer.c#L207): 0x4720: in-place biquad. x1=r13 x2=r16 y1=r10 y2=r11 b0=r21 b1=r19 b2=r18 a1=r17 a2=r20 buffer = r14 + r7, r7 steps by 4 up to r22. Loop-carried: r7 r10 r11 r13 r16.
- [`nm_fast_00004C80(spu_context* ctx)`](../../GT5/src/native/native_mixer.c#L230): 0x4C80: biquad from r17 + r7 to r14 + r7. x1=r13 x2=r15 y1=r10 y2=r11 b0=r23 b1=r20 b2=r19 a1=r18 a2=r21. Loop-carried: r7 r10 r11 r13 r15. The mixer calls it once per enabled stage
- [`nm_fast_000044CC(spu_context* ctx)`](../../GT5/src/native/native_mixer.c#L268): 0x44CC: the resampler, an 8-tap polyphase FIR. One output sample per pass: pos = r17 + r12 (phase + accumulated pitch, 20.12 fixed point)
- [`nm_fast_00004E58(spu_context* ctx)`](../../GT5/src/native/native_mixer.c#L331): 0x4E58: mix one voice line into one bus with a volume ramp, a line (4 samples) per pass: dst\[r6\] = src\[r17 + r7\] \* gain + dst\[r6\]; gain += step; r6 += 16; r7 += 16 up to r10 gain = r5, step = r8 (four lanes each).
- [`nm_fast_00001908(spu_context* ctx)`](../../GT5/src/native/native_mixer.c#L385): 0x1908 + 0x1A2C: the ADPCM decoder. One 16-byte block -\> 28 samples, r67 blocks: 0x1908 byte 0 of the block at r66 = filter (high nibble) and shift (low nibble); the coefficient line c = LS\[r70 + 16\*filter\]
- [`nm_mode(void)`](../../GT5/src/native/native_mixer.c#L510)
- [`nm_add_range(nm_range* r, int n, uint32_t lsa, uint32_t bytes)`](../../GT5/src/native/native_mixer.c#L512)
- [`nm_ranges(spu_context* ctx, int fn, nm_range* r)`](../../GT5/src/native/native_mixer.c#L522): the lines each lifted function may store to, from its entry registers; -1 = not a state the fast block takes anyway (odd count, wrap), run the lifted function alone
- [`nm_copy_ranges(uint8_t* dst, const uint8_t* ls, const nm_range* r, int n)`](../../GT5/src/native/native_mixer.c#L544)
- [`NATIVE_SV(00001908)`](../../GT5/src/native/native_mixer.c#L644)
- [`gt5_jD58063CD_native_00004720(spu_context* ctx)`](../../GT5/src/native/native_mixer.c#L655): Thunks with the lifted functions' public signature and ABI (the registered / trampoline form).
- [`gt5_jD58063CD_native_00004C80(spu_context* ctx)`](../../GT5/src/native/native_mixer.c#L656)
- [`gt5_jD58063CD_native_000044CC(spu_context* ctx)`](../../GT5/src/native/native_mixer.c#L657)
- [`gt5_jD58063CD_native_00004E58(spu_context* ctx)`](../../GT5/src/native/native_mixer.c#L658)
- [`gt5_jD58063CD_native_00001908(spu_context* ctx)`](../../GT5/src/native/native_mixer.c#L661): 0x1908 is only equivalent to the lifted code together with 0x1A2C (it replaces the block loop): test it in the hooked build, on the region.

## native_mixer.h

[GT5/src/native/native\_mixer.h](../../GT5/src/native/native_mixer.h), 46 lines

Native fast paths for the mixer job jD58063CD: see native\_mixer.c and notes.md.

## native_ports.py

[GT5/src/native/native\_ports.py](../../GT5/src/native/native_ports.py), 496 lines

The native SPU functions of version 1.00's job images in the images of the other game versions.

native\_ports.py --gt5 \<GT5 folder\> --natives \<list\> --out \<folder\> \[--fast-float \<image,...\>\] \[--fast-double \<image,...\>\] \[--seconds \<n\>\] native\_ports.py --pin \<image file\> \<function address:instructions\[:operand addresses not hashed\]\> ... native\_ports.py --pin-job \<image file\>

natives.txt names images: the job images of version 1.00 (and what later versions kept of them byte for byte). A game update rebuilds most jobs: the same functions sit at other addresses, in an image with another name. The build runs this script when it is configured. It reads this copy's own job images (GT5/analysis), looks in every image natives.txt does not name for the functions native\_ports.txt describes, and writes into \<folder\>:

- [`words(blob)`](../../GT5/src/native/native_ports.py#L72)
- [`operand(w, pc)`](../../GT5/src/native/native_ports.py#L77): (kind, address) of an instruction that names a place: 'br' (branches), 'ls' (lqr, stqr, lqa, stqa), 'ila', 'hint'.
- [`loose(w)`](../../GT5/src/native/native_ports.py#L92): The word without any place it names (for the search, and for whole jobs).
- [`fn_sha1(ws, base, a, n, masked)`](../../GT5/src/native/native_ports.py#L102): The SHA-1 of a function's code; masked: offsets whose operand is not part of it.
- [`crc4(lw, i)`](../../GT5/src/native/native_ports.py#L118)
- [`job_sha1(blob)`](../../GT5/src/native/native_ports.py#L122)
- [`sha1_text(p)`](../../GT5/src/native/native_ports.py#L126)
- [`Source.__init__(self, name, image, floats)`](../../GT5/src/native/native_ports.py#L132)
- [`read_table(p)`](../../GT5/src/native/native_ports.py#L145)
- [`Image.__init__(self, name, blob, lifted)`](../../GT5/src/native/native_ports.py#L181)
- [`Image.has_function(self, a)`](../../GT5/src/native/native_ports.py#L192)
- [`Image.match(self, s)`](../../GT5/src/native/native_ports.py#L197): Where the source's functions are in this image: ({address in s.image: address here}, {macro: value}), or None.
- [`write(p, text)`](../../GT5/src/native/native_ports.py#L222): Only when it changes: a file written again would be compiled again.
- [`wrapper(img, s, to, macros, rename)`](../../GT5/src/native/native_ports.py#L232): port\_\<source\>: the names of the image's functions under those the source uses, then the source.
- [`Ports.__init__(self, gt5, natives, out, floats)`](../../GT5/src/native/native_ports.py#L277)
- [`Ports.blob(self, name)`](../../GT5/src/native/native_ports.py#L297)
- [`Ports.float_model(self, name)`](../../GT5/src/native/native_ports.py#L304)
- [`Ports.inputs(self)`](../../GT5/src/native/native_ports.py#L307): What the results depend on besides the images, for a build folder that is configured again.
- [`Ports.image_key(self, name, common, home)`](../../GT5/src/native/native_ports.py#L318)
- [`Ports.files(self, name)`](../../GT5/src/native/native_ports.py#L324): What the build folder holds for an image: file -\> size.
- [`Ports.relift(self, im, addrs, loops)`](../../GT5/src/native/native_ports.py#L329): The WWS job lifted again, as the native functions know it and with these functions kept whole; the file. loops: hooks inside a loop, which no function may have a copy of (a copy would run without the native one).
- [`Ports.image(self, name, home)`](../../GT5/src/native/native_ports.py#L344)
- [`Ports.run(self, seconds=0, progress=False)`](../../GT5/src/native/native_ports.py#L405)
- [`main()`](../../GT5/src/native/native_ports.py#L465)

## native_sgen.h

[GT5/src/native/native\_sgen.h](../../GT5/src/native/native_sgen.h), 292 lines

The run-time half of a WWS job that sgen\_gen.py has written as ordinary C at build time from this copy's own game files (sgen\_\<image\>\_gen.inc). Included by src/native/sgen\_\<image\>.c, which defines SG\_IMG\_NAME and SG\_ENV and then SG\_HOOK(...) for the job's entry.

Switch, per image, read once: SG\_ENV (else GT5\_SGEN, else 1) 0 the lifted job (as before) 1 the generated job (default; one job in 4,096 still runs lifted, so that the log can say what the difference is) 2 the generated job, always Log: "\[sgen\] \<image\> runs as native code (...)" once, and every 10 s while it runs: "\[sgen\] \<image\>: N jobs as native code, N us each; N jobs as lifted code, N us each; longest N us" GT5\_SGEN\_AB=1: every other second of the game with the lifted job, and both averages in that line (a measurement).

In the log: `[sgen]`

- [`SGU(sgq q)`](../../GT5/src/native/native_sgen.h#L32)
- [`SGO(u128 v)`](../../GT5/src/native/native_sgen.h#L33)
- [`sg_lq(const uint8_t* p)`](../../GT5/src/native/native_sgen.h#L37)
- [`sg_sq(uint8_t* p, sgq q)`](../../GT5/src/native/native_sgen.h#L39)
- [`SGK(uint32_t a, uint32_t b, uint32_t c, uint32_t d)`](../../GT5/src/native/native_sgen.h#L46)
- [`sg_lq(const uint8_t* p)`](../../GT5/src/native/native_sgen.h#L48)
- [`sg_sq(uint8_t* p, sgq r)`](../../GT5/src/native/native_sgen.h#L49)
- [`SGL4(const uint8_t* p)`](../../GT5/src/native/native_sgen.h#L62)
- [`SGL2(const uint8_t* p)`](../../GT5/src/native/native_sgen.h#L63)
- [`SGL1(const uint8_t* p)`](../../GT5/src/native/native_sgen.h#L64)
- [`SGS4(uint8_t* p, uint32_t w)`](../../GT5/src/native/native_sgen.h#L66)
- [`SGS2(uint8_t* p, uint32_t w)`](../../GT5/src/native/native_sgen.h#L67)
- [`SGS1(uint8_t* p, uint32_t w)`](../../GT5/src/native/native_sgen.h#L68)
- [`sg_shl(uint32_t x, uint32_t n)`](../../GT5/src/native/native_sgen.h#L72): ---- operations whose helper works on quadwords only
- [`sg_rotm(uint32_t x, uint32_t n)`](../../GT5/src/native/native_sgen.h#L73)
- [`sg_rotma(uint32_t x, uint32_t n)`](../../GT5/src/native/native_sgen.h#L74)
- [`sg_rot(uint32_t x, uint32_t n)`](../../GT5/src/native/native_sgen.h#L75)
- [`sg_clz(uint32_t x)`](../../GT5/src/native/native_sgen.h#L76)
- [`sg_gb4(uint32_t w)`](../../GT5/src/native/native_sgen.h#L77)
- [`sg_ins1(uint32_t w, uint32_t b, uint32_t a, uint32_t i)`](../../GT5/src/native/native_sgen.h#L78)
- [`sg_ins2(uint32_t w, uint32_t h, uint32_t a, uint32_t i)`](../../GT5/src/native/native_sgen.h#L80)
- [`sg_stop(spu_context* ctx, uint32_t pc, uint32_t code)`](../../GT5/src/native/native_sgen.h#L101)
- [`sg_poll(spu_context* ctx, uint32_t sp)`](../../GT5/src/native/native_sgen.h#L119): The program would switch its interrupts on again here, and one waits: the job manager's handler runs now, on the stack below the job's, as from the lifted code: a call of a function that only returns takes it.
- [`sg_tron(void)`](../../GT5/src/native/native_sgen.h#L149)
- [`sg_enter(spu_context* ctx, uint32_t pc)`](../../GT5/src/native/native_sgen.h#L150)
- [`sg_same_bad(uint32_t at, const uint8_t* p, sgq q)`](../../GT5/src/native/native_sgen.h#L172)
- [`sg_clock(void)`](../../GT5/src/native/native_sgen.h#L196)
- [`sg_clock_us(void)`](../../GT5/src/native/native_sgen.h#L197)
- [`sg_clock(void)`](../../GT5/src/native/native_sgen.h#L199)
- [`sg_clock_us(void)`](../../GT5/src/native/native_sgen.h#L200)
- [`sg_read_mode(void)`](../../GT5/src/native/native_sgen.h#L202)
- [`sg_pick(long long t0)`](../../GT5/src/native/native_sgen.h#L212): does the job that begins at t0 run as native code?
- [`sg_print(void)`](../../GT5/src/native/native_sgen.h#L220)
- [`sg_done(int native, long long t0)`](../../GT5/src/native/native_sgen.h#L238)

## native_skept.h

[GT5/src/native/native\_skept.h](../../GT5/src/native/native_skept.h), 2127 lines

Kept draws from inside the model program (libs/video/rsx\_scene.h of the runtime): included by the code sgen\_gen.py writes, which hands it the program's own procedures (SKC\_...) and the places of its tables (SKEPT\_...).

In the log: `[scene-job]`

- [`sk_mix(uint64_t h, uint64_t w)`](../../GT5/src/native/native_skept.h#L288)
- [`sk_hash(uint64_t h, const uint8_t* p, uint32_t n)`](../../GT5/src/native/native_skept.h#L289)
- [`skept_vp_bit(spu_context* ctx, uint32_t sp, uint32_t vprog)`](../../GT5/src/native/native_skept.h#L298): Is the 0x142C word of this vertex program 1? (what the program does behind loading it)
- [`skept_forget(spu_context* ctx, uint32_t sp, uint32_t bit)`](../../GT5/src/native/native_skept.h#L306): The program knows nothing any more of what is set, but for the pass's own. bit: what it believes of 0x142C
- [`skept_room(spu_context* ctx, uint32_t sp, uint32_t words)`](../../GT5/src/native/native_skept.h#L322): Room for so many words in the program's own way; NULL: there is none.
- [`skept_own_kind(uint32_t k)`](../../GT5/src/native/native_skept.h#L344): The kinds that are made from the model's matrix (the program's table of them, 0x26800 in 1.00, names what makes each).
- [`skept_row_put(uint32_t to, const uint8_t* v, int swap, uint32_t lab)`](../../GT5/src/native/native_skept.h#L364): One constant into the rows; a later one for the same place takes the earlier one's.
- [`skept_one(spu_context* ctx, uint32_t h1, uint32_t v1, uint32_t table)`](../../GT5/src/native/native_skept.h#L384): Constants a shader has from the material, but the material from one instance of the model: a car's paint and dirt, its lamps, a flickering sign.
- [`skept_parse(spu_context* ctx, const uint8_t* p, const uint8_t* e, uint32_t h1, uint32_t v1, ...)`](../../GT5/src/native/native_skept.h#L413)
- [`skept_unstill(spu_context* ctx)`](../../GT5/src/native/native_skept.h#L498): The next part is written the ordinary way: the matrices are to be written for it.
- [`skept_plain(spu_context* ctx)`](../../GT5/src/native/native_skept.h#L502)
- [`skept_never(spu_context* ctx)`](../../GT5/src/native/native_skept.h#L504): ... and always will be: a model with such a part in the picture is the program's.
- [`skept_bare(spu_context* ctx)`](../../GT5/src/native/native_skept.h#L510): It has no shader or material (yet). If it isn't in the picture either, it may just not be loaded.
- [`skept_again(uint64_t h)`](../../GT5/src/native/native_skept.h#L513): Was this key there in the picture before (or in this one already)?
- [`skept_restless(uint64_t who, uint64_t data)`](../../GT5/src/native/native_skept.h#L522)
- [`sk_hash4(uint64_t* h, const uint8_t* p, uint32_t n)`](../../GT5/src/native/native_skept.h#L545): Everything the constants are made from beside the shader pair: the four matrices, the pass and its variables, what comes with the model. What the program believes is set
- [`skept_env_now(spu_context* ctx, uint32_t pose)`](../../GT5/src/native/native_skept.h#L569): As long as the program believes its shader's constants are set (SK\_MARK) only a matrix can be another one, and every load of a matrix sets DIRTY's bit 0; whatever changes anything else makes it forget the shader.
- [`skept_due(spu_context* ctx, uint32_t fr)`](../../GT5/src/native/native_skept.h#L638): What belongs to the pass and still waits to be written stands in front of a kept part.
- [`skept_draw(spu_context* ctx, uint32_t fr, const skept_vals* v, uint64_t key, uint32_t slot)`](../../GT5/src/native/native_skept.h#L644): One DRAW. 0: there is no room for it.
- [`skept_put_moving(uint8_t* p, uint32_t n)`](../../GT5/src/native/native_skept.h#L658)
- [`skept_draw_moving(spu_context* ctx, uint32_t fr, const skept_vals* v, uint64_t key, uint32_t slot, ...)`](../../GT5/src/native/native_skept.h#L663)
- [`skept_drawn(spu_context* ctx, uint32_t fr, uint32_t bit)`](../../GT5/src/native/native_skept.h#L676): ... and behind the last one the program knows nothing any more of what is set. bit: the last one's (skept\_vals)
- [`skept_off(spu_context* ctx, uint32_t mask)`](../../GT5/src/native/native_skept.h#L690): The arrays of this mask are switched off next: 1: needn't be. A model ends with that for all 16, two words each, whether one is on or not.
- [`skm_data(const skm_part* p, const uint8_t* rec)`](../../GT5/src/native/native_skept.h#L699)
- [`skept_vp_bytes(uint32_t ea)`](../../GT5/src/native/native_skept.h#L709): The vertex program in memory: a head of 32 bytes, behind it its lists and instructions (how long: as the program reads it, 21CF0 in 1.00).
- [`skept_pieces(spu_context* ctx, const uint8_t* part, uint32_t level, skept_set* o)`](../../GT5/src/native/native_skept.h#L724)
- [`skept_deep(const float* b)`](../../GT5/src/native/native_skept.h#L754): Does all of this box lie between the near and the far plane? (native\_w018CAD00.c, nc\_box, but for its margin at the far one: half of what is to be seen lies in the last thousandth of a depth buffer)
- [`skept_level(uint32_t level)`](../../GT5/src/native/native_skept.h#L818)
- [`skept_part(spu_context* ctx, uint32_t sp, uint32_t part, uint32_t kind, uint32_t head, ...)`](../../GT5/src/native/native_skept.h#L976)
- [`skm_find(uint64_t id)`](../../GT5/src/native/native_skept.h#L992)
- [`skm_take(void)`](../../GT5/src/native/native_skept.h#L1001)
- [`skm_drop(void* l)`](../../GT5/src/native/native_skept.h#L1011): (there is room: looked at before)
- [`skm_drop_one(skm_one* o)`](../../GT5/src/native/native_skept.h#L1015)
- [`skm_put(uint64_t id, const skm_part* p, uint32_t n, uint32_t off, uint32_t z1, uint32_t w120, ...)`](../../GT5/src/native/native_skept.h#L1016)
- [`skm_dear(skm_list* l, uint32_t w, uint32_t why)`](../../GT5/src/native/native_skept.h#L1055)
- [`skm_answer(spu_context* ctx, uint32_t pose, uint32_t var, uint32_t* v, uint32_t* acts)`](../../GT5/src/native/native_skept.h#L1126): What the instance answers (12BA8 in 1.00): at +8 it names a list of {number, where}, sorted, and there stand commands: turn, move, load a matrix, write variables, at the end "the answer is n".
- [`skm_answer_pass(spu_context* ctx, uint32_t var, uint32_t kind)`](../../GT5/src/native/native_skept.h#L1150): A choice by something of the pass (numbers from 10000 on).
- [`skm_f(const uint8_t* p)`](../../GT5/src/native/native_skept.h#L1231)
- [`skm_boxed(spu_context* ctx, const skm_part* p, uint32_t pose)`](../../GT5/src/native/native_skept.h#L1246): Is a part's box looked at at all? Not in passes that say so, not for models that say so.
- [`skm_box(spu_context* ctx, const skm_part* p, uint32_t pose)`](../../GT5/src/native/native_skept.h#L1248): Is a part in the picture? Its box, then the cone from within which nothing of it is seen.
- [`skm_sees(spu_context* ctx, const skm_part* p, uint32_t pose)`](../../GT5/src/native/native_skept.h#L1275): Is anything of a part of a model to be seen? As skm\_box; and a car's part that has no box of its own has its pieces' (left, right, above, below: what lies in front of or behind a shadow map's space counts there).
- [`skm_never(spu_context* ctx, uint32_t part, uint32_t idx, uint32_t kind)`](../../GT5/src/native/native_skept.h#L1290): What a part's flags and layer say for this kind of pass, whatever the camera does.
- [`skm_car(spu_context* ctx, uint32_t fr, const skm_part* p)`](../../GT5/src/native/native_skept.h#L1349): A car's part of a list: is it still what its key was made from?
- [`skg_row(uint32_t lab)`](../../GT5/src/native/native_skept.h#L1413): The row of the pass that has this label; matrices take four at once, one behind the other. \~0: there is no room.
- [`skg_is_own(uint32_t lab)`](../../GT5/src/native/native_skept.h#L1430)
- [`skg_found(uint32_t row)`](../../GT5/src/native/native_skept.h#L1438): A formula that was taken for the pass's gave two models different values: it is the object's.
- [`skg_first(uint32_t lab)`](../../GT5/src/native/native_skept.h#L1448)
- [`skg_varies(uint32_t lab)`](../../GT5/src/native/native_skept.h#L1449)
- [`skg_found_vary(uint32_t lab)`](../../GT5/src/native/native_skept.h#L1455)
- [`skm_one_data(const skm_one* o)`](../../GT5/src/native/native_skept.h#L1462)
- [`skm_next(spu_context* ctx, uint32_t fr, const skm_plan* pl, uint32_t pose, uint32_t* at, ...)`](../../GT5/src/native/native_skept.h#L1470): The steps of a plan, up to the first part under a matrix that hasn't been there: its number, -1: all are done. Without a plan there is one: 0.
- [`skm_keep(spu_context* ctx, skm_kept* k)`](../../GT5/src/native/native_skept.h#L1495)
- [`skm_back(spu_context* ctx, const skm_kept* k)`](../../GT5/src/native/native_skept.h#L1503)
- [`skm_look(spu_context* ctx, uint32_t fr)`](../../GT5/src/native/native_skept.h#L1514)
- [`skm_clip_row(uint8_t w[16], uint32_t k)`](../../GT5/src/native/native_skept.h#L1518)
- [`skg_in(const skm_part* p, uint32_t now)`](../../GT5/src/native/native_skept.h#L1521): Can this part be in a model now?
- [`skg_name(skg_names* o, uint32_t lab, uint32_t sym)`](../../GT5/src/native/native_skept.h#L1529): The number of an own row, new ones behind the others; \~0: no room. sym: which of the values this label has in the list
- [`skg_where(skg_names* o, uint32_t lab, const skm_plan* pl, uint32_t c, int track)`](../../GT5/src/native/native_skept.h#L1538): Which row a label's value is, under a matrix of the list's.
- [`skg_add(skm_one* o, skg_names* nm, const skg_set* t, const skm_plan* pl, uint32_t g, int track, ...)`](../../GT5/src/native/native_skept.h#L1551): Into which model the next part goes: how its values and its boxes' matrix are named. 0: it doesn't fit any more.
- [`skept_pass(spu_context* ctx, uint32_t fr)`](../../GT5/src/native/native_skept.h#L1698): The pass's rows into the commands, with room for all that are known by now.
- [`skept_pass_row(spu_context* ctx, uint32_t i, const uint8_t* v)`](../../GT5/src/native/native_skept.h#L1711): One of them, now that a model needs it: PASS may still lie in the program's buffer or be in main memory already.
- [`skg_set1(skm_list* l, const skm_one* o, uint32_t g, uint32_t c, uint32_t lab, uint32_t t, ...)`](../../GT5/src/native/native_skept.h#L1724): One value where it belongs. 0: it can't be: a label was taken for something else (the list is made anew, with what is known now).
- [`skept_send_pass(spu_context* ctx, uint32_t fr)`](../../GT5/src/native/native_skept.h#L1758): The pass's rows, before the first model that needs them.
- [`skept_send(spu_context* ctx, uint32_t fr, const skm_one* o, uint32_t s)`](../../GT5/src/native/native_skept.h#L1768)
- [`skm_shown(spu_context* ctx, uint32_t fr, const skm_list* l, const skm_one* o, uint32_t i, ...)`](../../GT5/src/native/native_skept.h#L1791): A part of model g: is it to be seen in this picture? What the program's own two tests leave out is left out here, too.
- [`skm_between(spu_context* ctx, uint32_t fr, skm_list* l, const skm_one* o, uint32_t i, uint32_t pose)`](../../GT5/src/native/native_skept.h#L1801): A part that is in no model: 0: not in the picture; 1: it is, and the program draws it at its place. If that is within a model, the model isn't sent and is made anew in two
- [`skm_fits(spu_context* ctx, uint32_t fr, skm_list* l, uint32_t i, uint32_t g)`](../../GT5/src/native/native_skept.h#L1813): A car's part of model g: is it what the model has? If not, that model isn't sent in this picture, and the part stays out of the next one for a while
- [`skm_refused(skm_list* l, skm_one* o, uint32_t g)`](../../GT5/src/native/native_skept.h#L1830): The renderer refuses a model: it isn't ready, or a part of it wasn't drawn for a while or has to be looked at again (rsx\_scene\_ask).
- [`skept_whole(spu_context* ctx, uint32_t fr, skm_list* l, uint32_t pose, uint32_t kind)`](../../GT5/src/native/native_skept.h#L1954)
- [`skept_send(spu_context* ctx, uint32_t fr, const skm_one* o, uint32_t s)`](../../GT5/src/native/native_skept.h#L1955)
- [`skept_print(void)`](../../GT5/src/native/native_skept.h#L2045)
- [`skept_begin(void)`](../../GT5/src/native/native_skept.h#L2070)
- [`skept_end(void)`](../../GT5/src/native/native_skept.h#L2093)

## native_snd.c

[GT5/src/native/native\_snd.c](../../GT5/src/native/native_snd.c), 114 lines

The switch and the run-both-and-compare mode of the native sound fast paths (native\_snd.h): reverb native\_jFE031AF6.c, EQ native\_jEB79FDFC.c.

This file belongs to no job: it includes no spu\_recomp.h and needs only the runtime\\spu include directory (build it like spu\_native.c; nothing in it depends on the float flags of a job).

Settings: `GT5_NATIVE_SND`

In the log: `[native-snd]`

- [`ns_copy_ranges(uint8_t* dst, const uint8_t* ls, const ns_range* r, int n)`](../../GT5/src/native/native_snd.c#L55)

## native_snd.h

[GT5/src/native/native\_snd.h](../../GT5/src/native/native_snd.h), 170 lines

Shared pieces of the native fast paths for GT5's sound modules other than the mixer (native\_jFE031AF6.c = reverb "socetverb", native\_jEB79FDFC.c = EQ "socepdideq"; native\_snd.c = the switch and the compare mode).

Same scheme as the mixer (native\_mixer.c): a native function 1. checks the preconditions of its fast block, 2. advances the lifted loop by K whole passes, writing only what K passes leave behind (the loop-carried registers in ctx-\>gpr\[\] and the local-store lines stored), 3. tail-calls the ORIGINAL lifted function (...\_orig\_sv), which does the remaining passes (always \>= 1), the code after the loop and the hand-over to the next function.

- [`ns_mode(void)`](../../GT5/src/native/native_snd.h#L49)
- [`ns_add_range(ns_range* r, int n, uint32_t lsa, uint32_t bytes)`](../../GT5/src/native/native_snd.h#L65): add the lines that hold LS bytes \[lsa, lsa+bytes) to r\[n\]; -1 (and it stays -1) when they run past the end of local store
- [`ns_bswap(__m128i x)`](../../GT5/src/native/native_snd.h#L100): local store is big-endian; host lane i = SPU word i
- [`ns_line(uint8_t* ls, uint32_t lsa)`](../../GT5/src/native/native_snd.h#L103)
- [`ns_ldq(const uint8_t* p)`](../../GT5/src/native/native_snd.h#L104)
- [`ns_stq(uint8_t* p, __m128 v)`](../../GT5/src/native/native_snd.h#L105)
- [`ns_reg(u128 a)`](../../GT5/src/native/native_snd.h#L106)
- [`ns_u128(__m128 v)`](../../GT5/src/native/native_snd.h#L107)
- [`ns_splat_add(u128 r, uint32_t d)`](../../GT5/src/native/native_snd.h#L108)
- [`ns_flush(__m128 r)`](../../GT5/src/native/native_snd.h#L111): the lifted helpers' "-0 becomes +0" (spu\_\_x8\_flush)
- [`ns_mag(__m128 t)`](../../GT5/src/native/native_snd.h#L117): Range bookkeeping: NS\_ACC folds \|t\| (as an integer) into a running maximum; ns\_bad says whether any folded lane failed the lifted helpers' test \|t\| \< FLT\_MAX, i.e. is FLT\_MAX, infinity or NaN.
- [`ns_bad(__m128i acc)`](../../GT5/src/native/native_snd.h#L119)
- [`ns_is(u128 r, uint32_t w0, uint32_t w1, uint32_t w2, uint32_t w3)`](../../GT5/src/native/native_snd.h#L123): a register holding a shufb control in a known pattern
- [`ns_diag_armed(void)`](../../GT5/src/native/native_snd.h#L128): An armed LS diagnostic (SPU\_LS\_WATCH & co.) must see every access: those runs stay lifted. The gates are -1 until the first lifted access settles them.
- [`ns_dreg(u128 a)`](../../GT5/src/native/native_snd.h#L132): Doubles: SPU doubleword i = (\_u32\[2i\] \<\< 32) \| \_u32\[2i+1\]; as a host \_\_m128d the two 32-bit halves of each doubleword are swapped.
- [`ns_du128(__m128d v)`](../../GT5/src/native/native_snd.h#L135)
- [`ns_dfinite(__m128d v)`](../../GT5/src/native/native_snd.h#L139): both doubles finite (exponent below 0x7FF)

## native_trees.c

[GT5/src/native/native\_trees.c](../../GT5/src/native/native_trees.c), 371 lines

The job that puts the trees beside a track together (w0163FE00; w017A9900 in 2.01 and w01534E80 in 2.11 and 2.17, native\_trees\_201.c and native\_trees\_2xx.c), one group of trees at a time: hooked at the test of the loop over a group's visible trees, it does all of them and goes on after the loop.

In the log: `[tree-job]`

- [`nt_w(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_trees.c#L109)
- [`nt_h(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_trees.c#L110)
- [`nt_f(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_trees.c#L111)
- [`nt_put(spu_context* ctx, int r, uint32_t v)`](../../GT5/src/native/native_trees.c#L112)
- [`nt_init(void)`](../../GT5/src/native/native_trees.c#L114)
- [`nt_begin(const spu_context* ctx, uint32_t view, nt_group* g)`](../../GT5/src/native/native_trees.c#L129): ---- once a group: the light's part of the product, the picture's four sides in the world
- [`nt_cross(nt_v3 a, nt_v3 b)`](../../GT5/src/native/native_trees.c#L161)
- [`nt_norm(nt_v3 a)`](../../GT5/src/native/native_trees.c#L166)
- [`nt_2(const float* p)`](../../GT5/src/native/native_trees.c#L173)
- [`nt_load(const uint8_t* a, const uint8_t* b, __m256i sw)`](../../GT5/src/native/native_trees.c#L174)
- [`nt_tree(spu_context* ctx, const nt_group* g, uint32_t tree, uint32_t view, uint32_t extra, ...)`](../../GT5/src/native/native_trees.c#L180): one tree; 0 = nothing was done, the game's code has to do it
- [`nt_log(void)`](../../GT5/src/native/native_trees.c#L309)
- [`nt_free(spu_context* ctx)`](../../GT5/src/native/native_trees.c#L322): how much of the frame's memory for trees is left: the game's own routine, which looks before every tree. Here it looks once, a few microseconds before the group's part is taken (that looks again, as ever).
- [`gt5_tree_job_set(int on)`](../../GT5/src/native/native_trees.c#L334)
- [`gt5_tree_job_get(long long* v)`](../../GT5/src/native/native_trees.c#L335)
- [`NT_NATIVE_SV(spu_context* ctx)`](../../GT5/src/native/native_trees.c#L338)

## native_trees_201.c

[GT5/src/native/native\_trees\_201.c](../../GT5/src/native/native_trees_201.c), 31 lines

native\_trees.c for the trees' job of 2.01 (w017A9900): the same job at other addresses and in other registers, with a look at the memory that is left before every tree.

## native_trees_2xx.c

[GT5/src/native/native\_trees\_2xx.c](../../GT5/src/native/native_trees_2xx.c), 32 lines

native\_trees.c for the trees' job of 2.11 and 2.17 (w01534E80): the same job at other addresses and in other registers, with a look at the memory that is left before every tree.

## native_v8.h

[GT5/src/native/native\_v8.h](../../GT5/src/native/native_v8.h), 470 lines

The natives' eight-wide code on a processor without AVX2 (GT5\_CPU=avx-fma, avx, sse42).

The natives of the drawing jobs (native\_w018CAD00.c and the others that include this) are written once, with AVX2's instructions: eight numbers a step. Until now a build for an older processor left them out and ran the PS3's program step by step in their place, and the kept cars (GT5\_CAR\_KEEP), which live in one of them, with it. On a Xeon E3-1240 V2 (3rd generation Core, AVX without AVX2) the car job alone then took 122 ms of processor time a picture.

- [`v8_sllv(__m128i a, __m128i n)`](../../GT5/src/native/native_v8.h#L46): each number shifted by its own count; a count of 32 or more gives 0, as the instruction does
- [`v8_srlv(__m128i a, __m128i n)`](../../GT5/src/native/native_v8.h#L53)
- [`v8_dup(__m128 a)`](../../GT5/src/native/native_v8.h#L68)
- [`v8_fnmsub4(__m128 a, __m128 b, __m128 c)`](../../GT5/src/native/native_v8.h#L69): -(a\*b) - c
- [`v8_cmp4(__m128 a, __m128 b, const int p)`](../../GT5/src/native/native_v8.h#L79): the predicates the natives use; the operands' order gives the ones SSE has no form for
- [`v8_cmp2(__m128d a, __m128d b, const int p)`](../../GT5/src/native/native_v8.h#L95)
- [`v8_from_half(__m128i h)`](../../GT5/src/native/native_v8.h#L114): half floats (F16C: every processor with AVX2 has it, one below need not), as the instructions give them; whatever the rounding mode is
- [`v8_to_half(__m128 f)`](../../GT5/src/native/native_v8.h#L126): to the nearest
- [`v8_blendv8(v8_i a, v8_i b, v8_i m)`](../../GT5/src/native/native_v8.h#L154): whole numbers
- [`v8_pair(__m128i l, __m128i h)`](../../GT5/src/native/native_v8.h#L169)
- [`v8_set1_32(int x)`](../../GT5/src/native/native_v8.h#L170)
- [`v8_set1_64(long long x)`](../../GT5/src/native/native_v8.h#L171)
- [`v8_set1_16(short x)`](../../GT5/src/native/native_v8.h#L172)
- [`v8_set1_8(char x)`](../../GT5/src/native/native_v8.h#L173)
- [`v8_zero_i(void)`](../../GT5/src/native/native_v8.h#L174)
- [`v8_dup_i(__m128i v)`](../../GT5/src/native/native_v8.h#L175)
- [`v8_dup32(__m128i v)`](../../GT5/src/native/native_v8.h#L176)
- [`v8_setr32(int a, int b, int c, int d, int e, int f, int g, int h)`](../../GT5/src/native/native_v8.h#L177)
- [`v8_set64(long long d, long long c, long long b, long long a)`](../../GT5/src/native/native_v8.h#L178)
- [`v8_setr8(char a0, char a1, char a2, char a3, char a4, char a5, char a6, char a7, char a8, char a9, ...)`](../../GT5/src/native/native_v8.h#L179)
- [`v8_load_i(const void* p)`](../../GT5/src/native/native_v8.h#L184)
- [`v8_store_i(void* p, v8_i a)`](../../GT5/src/native/native_v8.h#L185)
- [`v8_low_i(v8_i a)`](../../GT5/src/native/native_v8.h#L186)
- [`v8_low_only(__m128i a)`](../../GT5/src/native/native_v8.h#L187)
- [`v8_testz(v8_i a, v8_i b)`](../../GT5/src/native/native_v8.h#L188)
- [`v8_mask8(v8_i a)`](../../GT5/src/native/native_v8.h#L189)
- [`v8_wide_u8(__m128i a)`](../../GT5/src/native/native_v8.h#L190)
- [`v8_wide_u16(__m128i a)`](../../GT5/src/native/native_v8.h#L191)
- [`v8_wide_s16(__m128i a)`](../../GT5/src/native/native_v8.h#L192)
- [`v8_wide_u32(__m128i a)`](../../GT5/src/native/native_v8.h#L193)
- [`v8_wide_s32(__m128i a)`](../../GT5/src/native/native_v8.h#L194)
- [`v8_pick32(v8_i a, v8_i n)`](../../GT5/src/native/native_v8.h#L196): eight numbers picked from all eight, by an index each (its low three bits)
- [`v8_half2(v8_i a, v8_i b, const int k)`](../../GT5/src/native/native_v8.h#L206)
- [`v8_perm2(v8_i a, v8_i b, const int k)`](../../GT5/src/native/native_v8.h#L207)
- [`v8_q(v8_i a, const int k)`](../../GT5/src/native/native_v8.h#L208)
- [`v8_perm4(v8_i a, const int k)`](../../GT5/src/native/native_v8.h#L209)
- [`v8_gather64(const void* p, __m128i n, const int scale)`](../../GT5/src/native/native_v8.h#L217): four of eight bytes
- [`v8_mload4(const int* p, __m128i m)`](../../GT5/src/native/native_v8.h#L225): only the marked numbers are read or written (the others may lie outside the memory)
- [`v8_mstore4(int* p, __m128i m, __m128i v)`](../../GT5/src/native/native_v8.h#L235)
- [`v8_mload(const int* p, v8_i m)`](../../GT5/src/native/native_v8.h#L244)
- [`v8_mstore(int* p, v8_i m, v8_i v)`](../../GT5/src/native/native_v8.h#L245)
- [`v8_pairf(__m128 l, __m128 h)`](../../GT5/src/native/native_v8.h#L248): floats
- [`v8_set1(float x)`](../../GT5/src/native/native_v8.h#L253)
- [`v8_zero(void)`](../../GT5/src/native/native_v8.h#L254)
- [`v8_dupf(__m128 v)`](../../GT5/src/native/native_v8.h#L255)
- [`v8_bcast4(const __m128* p)`](../../GT5/src/native/native_v8.h#L256)
- [`v8_setr(float a, float b, float c, float d, float e, float f, float g, float h)`](../../GT5/src/native/native_v8.h#L257)
- [`v8_load(const float* p)`](../../GT5/src/native/native_v8.h#L258)
- [`v8_store(float* p, v8_f a)`](../../GT5/src/native/native_v8.h#L259)
- [`v8_low(v8_f a)`](../../GT5/src/native/native_v8.h#L260)
- [`v8_mask(v8_f a)`](../../GT5/src/native/native_v8.h#L261)
- [`v8_rsqrt(v8_f a)`](../../GT5/src/native/native_v8.h#L262)
- [`v8_sqrt(v8_f a)`](../../GT5/src/native/native_v8.h#L263)
- [`v8_i2f(v8_i a)`](../../GT5/src/native/native_v8.h#L264)
- [`v8_f2i(v8_f a)`](../../GT5/src/native/native_v8.h#L265)
- [`v8_f2it(v8_f a)`](../../GT5/src/native/native_v8.h#L266)
- [`v8_fi(v8_f a)`](../../GT5/src/native/native_v8.h#L267)
- [`v8_if(v8_i a)`](../../GT5/src/native/native_v8.h#L268)
- [`v8_pickf(v8_f a, v8_i n)`](../../GT5/src/native/native_v8.h#L269)
- [`v8_gather(const float* p, v8_i n, const int scale)`](../../GT5/src/native/native_v8.h#L270)
- [`v8_zerod(void)`](../../GT5/src/native/native_v8.h#L285): doubles
- [`v8_id(v8_i a)`](../../GT5/src/native/native_v8.h#L287)
- [`v8_di(v8_d a)`](../../GT5/src/native/native_v8.h#L288)

## native_voicefx.c

[GT5/src/native/native\_voicefx.c](../../GT5/src/native/native_voicefx.c), 32 lines

A place in GT5's sound mixer job (socisynth, jD58063CD) where one voice's samples are complete: decoded, pitched, at their volume and through the filters at the source, but not yet sent to the speakers. gt5\_enginesound.cpp works on the samples there (GT5\_ENGINE\_SOUND); with it off nothing is touched and one word is read.

0x4888 is where both ways through the voice loop (0x31D8) meet, once per playing voice and block: r81 the voice (656 bytes), in the array of 128 at r84, so its number is (r81 - r84) / 656 r84 + 0x14834 where its 256 samples lie: floats in the machine's order, 16-byte lines Both registers are the loop's own and are read again after this place, so they are current. Only the samples are changed: no register, nothing else in the local store. The same code is at 0x4880 in jCB9BD024 (2.11 and 2.17); native\_ports.txt finds it.

- [`gt5_jD58063CD_spu_func_00004888_sv(spu_context* ctx)`](../../GT5/src/native/native_voicefx.c#L19)

## native_w01603480.c

[GT5/src/native/native\_w01603480.c](../../GT5/src/native/native_w01603480.c), 682 lines

The hot function of GT5's cockpit job w01603480 (EBOOT vaddr 0x01603480 in 01.00; the same function is at another place in the job image of 2.01, 2.11 and 2.17: native\_ports.txt).

In the log: `[grid]`

- [`nk_be32(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_w01603480.c#L94)
- [`nk_ps(__m256i x)`](../../GT5/src/native/native_w01603480.c#L95)
- [`nk_si(__m256 x)`](../../GT5/src/native/native_w01603480.c#L96)
- [`nk_mode(int m)`](../../GT5/src/native/native_w01603480.c#L103)
- [`nk_mix(uint64_t h, uint32_t w)`](../../GT5/src/native/native_w01603480.c#L125)
- [`nk_rsqrt(__m256 xf)`](../../GT5/src/native/native_w01603480.c#L188): 1 / sqrt(x) as frsqest and fi leave it, for x \> 0 with an exponent the host has.
- [`nk_abs(__m256i x)`](../../GT5/src/native/native_w01603480.c#L212)
- [`nk_eight(uint8_t* out, const nk_work* k, const nk_mats* E, const float* ew, const int32_t* A, ...)`](../../GT5/src/native/native_w01603480.c#L260): eight vertices; 0 when a length is 0 (its estimate is no number for the host)
- [`nk_mat_at(const nk_work* k, uint32_t a)`](../../GT5/src/native/native_w01603480.c#L314)
- [`nk_words(uint32_t a, uint32_t b, uint32_t c, uint32_t d)`](../../GT5/src/native/native_w01603480.c#L372)
- [`nk_below(uint32_t w, uint32_t lim)`](../../GT5/src/native/native_w01603480.c#L373)
- [`ne_div(u128 a, u128 b)`](../../GT5/src/native/native_w01603480.c#L495): a / b as the PS3 code does it: the estimate, then one step
- [`ne_side(uint32_t i, u128 n)`](../../GT5/src/native/native_w01603480.c#L501): the distance from the middle along one side: ((i + 0.5) / n - 0.5) \* 2
- [`ne_factor(u128 x, u128 yy)`](../../GT5/src/native/native_w01603480.c#L507): the factor: 1 / (max(x x + y y, 3/4) / (3/4)) ^ 16, by the logarithm and the power the PS3's library has
- [`ne_table(uint32_t w, uint32_t h)`](../../GT5/src/native/native_w01603480.c#L561)
- [`ne_pixels(__m256i px, const float* f, __m256i first)`](../../GT5/src/native/native_w01603480.c#L566)
- [`NK_NATIVE(spu_context* ctx)`](../../GT5/src/native/native_w01603480.c#L648)
- [`NE_NATIVE(spu_context* ctx)`](../../GT5/src/native/native_w01603480.c#L669)

## native_w01606C00.c

[GT5/src/native/native\_w01606C00.c](../../GT5/src/native/native_w01606C00.c), 1593 lines

Native x86 replacements for lifted SPU functions of GT5's job image w01606C00 (EBOOT vaddr 0x01606C00, loaded at local store 0x4000).

0x8038 the grid pass (the hottest SPU function of the workers): notes below. 0x5BA8 the fill loop of the image's memset (what the profile shows as 0x5BA4): after 0x8038. 0x7DC8 the pack pass (16-byte cells to 8-byte cells, with a running sum): at the end.

Build: the job's flags, as the game gives lifted SPU code, -O2 /w /GS- -mavx2 -mfma -ffp-contract=off -DSPU\_X86\_RZ\_ALWAYS=1 -DSPU\_USE\_DISPATCH\_MT plus -DNATIVE\_HOOKED in the game. Include directories: the job's folder (spu\_recomp.h), the runtime's spu folder (spu\_helpers.h, spu\_context.h) and this folder (native\_geo.h, blk\_\*.inc).

- [`nx8_ld(u128 a)`](../../GT5/src/native/native_w01606C00.c#L138)
- [`nx8_st(__m128i v)`](../../GT5/src/native/native_w01606C00.c#L139)
- [`nx8_lq(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_w01606C00.c#L140)
- [`nx8_sq(uint8_t* ls, uint32_t a, u128 v)`](../../GT5/src/native/native_w01606C00.c#L143)
- [`nx8_lq_log(const uint8_t* ls, __m128i* log, uint32_t* li, int mode, uint32_t a)`](../../GT5/src/native/native_w01606C00.c#L146)
- [`nx8_kconst(int i)`](../../GT5/src/native/native_w01606C00.c#L160)
- [`nx8_clear_flags(void)`](../../GT5/src/native/native_w01606C00.c#L168)
- [`nx8_restore_flags(void)`](../../GT5/src/native/native_w01606C00.c#L172)
- [`blk_prologue(RF* ctx, uint8_t* ls)`](../../GT5/src/native/native_w01606C00.c#L193): 0x8038 up to the first pass of 0x8238.
- [`blk_header(RF* ctx, const uint8_t* ls, __m128i* hl, int mode)`](../../GT5/src/native/native_w01606C00.c#L210): 0x8238 up to 0x8298: the header of one grid row. hl\[2\]: the two lines it loads.
- [`blk_cell(RF* ctx, uint8_t* ls, CellLog* lg, int mode)`](../../GT5/src/native/native_w01606C00.c#L226): 0x8298 up to 0x891C: one grid cell. Returns the basic blocks it ran (bit n-1 = block n), or 0 when the cell cannot be recorded (a stencil cell that claims more than MAXE entries)
- [`blk_exit(RF* ctx, const uint8_t* ls)`](../../GT5/src/native/native_w01606C00.c#L255): 0x891C after the last cell, 0x8934 after the last row, 0x8948: the function's end.
- [`state_init(State* st)`](../../GT5/src/native/native_w01606C00.c#L319)
- [`state_retain(State* st, uint32_t bb)`](../../GT5/src/native/native_w01606C00.c#L327): The cell in pool\[cur\] has run blocks `bb`: older records lose those blocks; one with none left is free again. The retained list stays in running order.
- [`state_apply_header(State* st)`](../../GT5/src/native/native_w01606C00.c#L341)
- [`state_replay(State* st, CellLog* lg)`](../../GT5/src/native/native_w01606C00.c#L345)
- [`state_materialise(State* st)`](../../GT5/src/native/native_w01606C00.c#L353): Bring RF to what the lifted function's registers hold after the last cell run so far: replay the retained cells in order, with the current row's header (which ran after every cell of earlier rows) in its place.
- [`nx8_plain_lanes(u128 x, unsigned lanes)`](../../GT5/src/native/native_w01606C00.c#L459)
- [`nx8_event_at(u128 r77, uint32_t u)`](../../GT5/src/native/native_w01606C00.c#L463)
- [`fast_setup(Fast* f, const State* st)`](../../GT5/src/native/native_w01606C00.c#L468): After the start of the function has run on RF: can this call use the fast path at all?
- [`nx8_lane_exact(uint32_t a, uint32_t b, uint32_t ncols)`](../../GT5/src/native/native_w01606C00.c#L517): The lifted code adds r62 to r53 once per cell (0x891C), each add truncated: a chain as long as the row, 6 cycles a link.
- [`nx8_r53_fill(__m128i* row, __m128i r53, __m128i r62, uint32_t ncols)`](../../GT5/src/native/native_w01606C00.c#L534)
- [`nx8_precompute(Pre* pre, const Fast* f, const uint8_t* ls, uint32_t r66_0, uint32_t r51row_0, ...)`](../../GT5/src/native/native_w01606C00.c#L614): Find the next (up to) eight occupied cells of the row from pre-\>scan on and do their 0x83D8 work. Names in comments are the lifted code's registers.
- [`nx8_deopt(spu_context* ctx, State* st, uint32_t pc, uint32_t k, __m128i r53, __m128i r51)`](../../GT5/src/native/native_w01606C00.c#L737): Hand the rest of the function to the lifted code at label `pc` (0x8238: before a row header; 0x8298: before the cell in column k).
- [`nx8_fault(State* st)`](../../GT5/src/native/native_w01606C00.c#L750): Harness self-test: one wrong bit in the last line a fast cell stored.
- [`nx8_native_sv(spu_context* ctx)`](../../GT5/src/native/native_w01606C00.c#L761): What the native code does not do: a pending interrupt (the lifted code leaves at the next label when
- [`nx8_finish(spu_context* ctx, uint32_t pc_lo, uint32_t pc_hi)`](../../GT5/src/native/native_w01606C00.c#L1195)
- [`ngeo_compare_whole(spu_context* ctx, unsigned addr, SPU_SV void (*native)(spu_context*), ...)`](../../GT5/src/native/native_w01606C00.c#L1206): Returns 0 when it did nothing (the caller then runs the lifted function as usual).
- [`NX8_NATIVE_SV(spu_context* ctx)`](../../GT5/src/native/native_w01606C00.c#L1241)
- [`gt5_w01606C00_native_00008038(spu_context* ctx)`](../../GT5/src/native/native_w01606C00.c#L1250): Thunk with the lifted functions' public signature and ABI (the registered / trampoline form).
- [`nfill_fast_fn(spu_context* ctx)`](../../GT5/src/native/native_w01606C00.c#L1315)
- [`ngeo_copy_out(uint8_t* dst, const uint8_t* ls, const ngeo_range* r, int nr)`](../../GT5/src/native/native_w01606C00.c#L1324)
- [`ngeo_compare_ranges(spu_context* ctx, unsigned addr, void (*fast)(spu_context*), ...)`](../../GT5/src/native/native_w01606C00.c#L1327)
- [`nfill_compare(spu_context* ctx)`](../../GT5/src/native/native_w01606C00.c#L1367)
- [`NFILL_NATIVE_SV(spu_context* ctx)`](../../GT5/src/native/native_w01606C00.c#L1375)
- [`gt5_w01606C00_native_00005BA8(spu_context* ctx)`](../../GT5/src/native/native_w01606C00.c#L1384)
- [`nx7_tab_init(void)`](../../GT5/src/native/native_w01606C00.c#L1438)
- [`nx7_body_sv(spu_context* ctx)`](../../GT5/src/native/native_w01606C00.c#L1567)
- [`nx7_native_sv(spu_context* ctx)`](../../GT5/src/native/native_w01606C00.c#L1573)
- [`NX7_NATIVE_SV(spu_context* ctx)`](../../GT5/src/native/native_w01606C00.c#L1582)
- [`gt5_w01606C00_native_00007DC8(spu_context* ctx)`](../../GT5/src/native/native_w01606C00.c#L1591)

## native_w0163C080.c

[GT5/src/native/native\_w0163C080.c](../../GT5/src/native/native_w0163C080.c), 531 lines

Native x86 replacements for lifted SPU functions of GT5's job image w0163C080 (EBOOT vaddr 0x0163C080, loaded at local store 0x4000):

0x66A8 one pass of the loop 0x6660..0x6770 (a falloff-weighted vector sum) 0x6418 normalise a vector when its length is in range, then the call of 0x4190 0x4AE0 append a 48-byte entry to a chunked list -- only with -DNATIVE\_GEO\_4AE0 (and its natives.txt line): exact, but against the lift with lazy -0 flush it is only 1.2-1.3x on a P-core and 1.0-1.2x on an E-core, and hooking it keeps the compiler from inlining it into its dozen callers. Off by default.

- [`n4_66A8_exact(spu_context* ctx, uint32_t sp, __m128i r9, __m128i r38, __m128i r34, __m128i r28, ...)`](../../GT5/src/native/native_w0163C080.c#L107): The long path of 0x66A8 from r12 on when some operation of it leaves the host range: each operation with the runtime's exact helper, the 14 registers that depend on the chain written again, and the store. Arguments
- [`n4_66A8_sv(spu_context* ctx)`](../../GT5/src/native/native_w0163C080.c#L137)
- [`n4_66A8_compare(spu_context* ctx)`](../../GT5/src/native/native_w0163C080.c#L230): The one line 0x66A8 can store to.
- [`N4_NATIVE_SV(000066A8)`](../../GT5/src/native/native_w0163C080.c#L234)
- [`gt5_w0163C080_native_000066A8(spu_context* ctx)`](../../GT5/src/native/native_w0163C080.c#L241)
- [`n4_6418_sv(spu_context* ctx)`](../../GT5/src/native/native_w0163C080.c#L267)
- [`n4_6418_compare(spu_context* ctx)`](../../GT5/src/native/native_w0163C080.c#L336): The lines 0x6418 (with the 0x4190 it calls) can store to: the vector, and the line at sp+144.
- [`N4_NATIVE_SV(00006418)`](../../GT5/src/native/native_w0163C080.c#L341)
- [`gt5_w0163C080_native_00006418(spu_context* ctx)`](../../GT5/src/native/native_w0163C080.c#L348)
- [`align(16)`](../../GT5/src/native/native_w0163C080.c#L376)
- [`n4_k7C50_ok(const uint8_t* ls)`](../../GT5/src/native/native_w0163C080.c#L381)
- [`n4_sh7C50(__m128i a, __m128i b)`](../../GT5/src/native/native_w0163C080.c#L389): the three shuffles with the image's controls
- [`n4_sh7C60(__m128i a, __m128i b)`](../../GT5/src/native/native_w0163C080.c#L390): a0 a1 b0 b1
- [`n4_sh7C70(__m128i a, __m128i b)`](../../GT5/src/native/native_w0163C080.c#L391): a2 b0 b1 b2
- [`n4_w0(__m128i v)`](../../GT5/src/native/native_w0163C080.c#L393)
- [`n4_insw(__m128i b, __m128i a, uint32_t pos)`](../../GT5/src/native/native_w0163C080.c#L395): insw(b, a, pos): b with word (pos \>\> 2) & 3 replaced by the preferred word of a
- [`n4_clgt(__m128i a, __m128i b)`](../../GT5/src/native/native_w0163C080.c#L399)
- [`n4_push(uint8_t* ls, __m128i r3, __m128i r4, __m128i r5, __m128i r6, __m128i r7, __m128i r8, ...)`](../../GT5/src/native/native_w0163C080.c#L407): 0: list full, nothing stored (t-\>r3, r14, r15 set); 1: stored; 2: stored and the chunk is full
- [`n4_push_regs(spu_context* ctx, const N4Push* t, int status)`](../../GT5/src/native/native_w0163C080.c#L441): The registers 0x4AE0 leaves, for status 0 (8 of them) or 1 / 2 (42).
- [`n4_4AE0_sv(spu_context* ctx)`](../../GT5/src/native/native_w0163C080.c#L468)
- [`n4_4AE0_compare(spu_context* ctx)`](../../GT5/src/native/native_w0163C080.c#L511): The lines 0x4AE0 can store to, from the entry state: the three lines of the new entry and the header's counters (word\[L\] and word\[L+4\]).
- [`N4_NATIVE_SV(00004AE0)`](../../GT5/src/native/native_w0163C080.c#L521)
- [`gt5_w0163C080_native_00004AE0(spu_context* ctx)`](../../GT5/src/native/native_w0163C080.c#L528)

## native_w018C3A80.c

[GT5/src/native/native\_w018C3A80.c](../../GT5/src/native/native_w018C3A80.c), 106 lines

The program that makes the car jobs, with kept car parts left out of the queue (GT5\_CAR\_KEEP, native\_carkeep.h; without it these three hooks are a test each).

- [`c3_be(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_w018C3A80.c#L43)
- [`c3_wr(spu_context* ctx, int ch, uint32_t x)`](../../GT5/src/native/native_w018C3A80.c#L44)
- [`c3_nothing(spu_context* ctx)`](../../GT5/src/native/native_w018C3A80.c#L47): what goes into a slot without a job
- [`gt5_w018C3A80_spu_func_000041A0_sv(spu_context* ctx)`](../../GT5/src/native/native_w018C3A80.c#L72)
- [`gt5_w018C3A80_spu_func_00008750_sv(spu_context* ctx)`](../../GT5/src/native/native_w018C3A80.c#L94)
- [`gt5_w018C3A80_spu_func_00004030_sv(spu_context* ctx)`](../../GT5/src/native/native_w018C3A80.c#L100)

## native_w018CAD00.c

[GT5/src/native/native\_w018CAD00.c](../../GT5/src/native/native_w018CAD00.c), 4139 lines

The triangle cull of GT5's per-batch geometry job w018CAD00 (workload 4, "GPUSyncArray"), and who does it: the SPU code as on the PS3, or the graphics card.

The job (an Edge-style geometry segment: one batch, one draw per job) transforms the batch's vertices, culls its triangles at 0xAB00, packs the kept ones, optionally renumbers the vertices the kept triangles use (vertex map), converts the list to 16-bit triples (0xDF00) and writes its own draw into the command-buffer hole (0x1036C: vertex arrays, SET\_INDEX\_ARRAY\_ADDRESS = ctx+0x11C, BEGIN(TRIANGLES), DRAW\_INDEX\_ARRAY 3\*kept, END, ring-buffer semaphores). It sets no cull, depth or blend state: the draw keeps what the PPU's command stream set before the hole.

Settings: `GT5_DRAWLESS`

In the log: `[cull]`, `[cull-alloc]`, `[cull-cmds]`, `[cull-code]`, `[cull-copy]`, `[cull-index]`, `[cull-prof]`, `[cull-skin]`, `[cull-small]`, `[cull-vtx]`, `[cull-x]`, `[cull-xf]`, `[drawless]`, `[job-dump]`, `[nx]`

- [`nc_be32(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_w018CAD00.c#L108)
- [`nc_be16(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_w018CAD00.c#L112)
- [`nc_st32(uint8_t* ls, uint32_t a, uint32_t v)`](../../GT5/src/native/native_w018CAD00.c#L116)
- [`nc_f(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_w018CAD00.c#L120)
- [`nc_mode(void)`](../../GT5/src/native/native_w018CAD00.c#L159)
- [`nc_report(void)`](../../GT5/src/native/native_w018CAD00.c#L184)
- [`nc_image_ok(const uint8_t* ls)`](../../GT5/src/native/native_w018CAD00.c#L223)
- [`nc_view_load(const uint8_t* ls, nc_call* c)`](../../GT5/src/native/native_w018CAD00.c#L243): the view block (c-\>view) and the batch matrix (c-\>bmat, 0: none) of c; 0: a number in them is not finite
- [`nc_parse(const spu_context* ctx, nc_call* c)`](../../GT5/src/native/native_w018CAD00.c#L262): 0 = not a call this file handles (left to the lifted cull)
- [`nc_rule(const nc_call* c, int mode)`](../../GT5/src/native/native_w018CAD00.c#L284): The facing rule as the renderer reads it (rsx\_dispatch.c): bit 0 two-sided, bit 1 flip, bit 2 the SPU's viewport x scale is negative, bit 3 its y scale; bits 8-9 the mode (1 the card culls, 2 compare: report only).
- [`nc_box(const uint8_t* ls, const nc_call* c)`](../../GT5/src/native/native_w018CAD00.c#L292)
- [`nc_scratch(size_t n)`](../../GT5/src/native/native_w018CAD00.c#L329): (checked against the lifted code: harness\\keepall.c). Returns 0 when an index is \>= the vertex count (nothing written; the lifted cull takes the call).
- [`nc_keep_all(uint8_t* ls, const nc_call* c, uint32_t* used_out)`](../../GT5/src/native/native_w018CAD00.c#L336)
- [`nc_keep_none(uint8_t* ls, const nc_call* c)`](../../GT5/src/native/native_w018CAD00.c#L381): nothing kept (the batch is off screen): what the lifted cull leaves that its callers read. With nothing kept it does not reach the map code, so word3 stays as the caller left it.
- [`nc_model(const uint8_t* ls, const nc_call* c, uint32_t* used_all)`](../../GT5/src/native/native_w018CAD00.c#L391)
- [`nc_dump_init(void)`](../../GT5/src/native/native_w018CAD00.c#L479)
- [`nc_dump(const spu_context* ctx, uint32_t routine)`](../../GT5/src/native/native_w018CAD00.c#L486)
- [`np_report(void)`](../../GT5/src/native/native_w018CAD00.c#L602)
- [`np_report_ex(int force)`](../../GT5/src/native/native_w018CAD00.c#L603)
- [`nc_np_jobs(void)`](../../GT5/src/native/native_w018CAD00.c#L690)
- [`nc_np_calls(int ev)`](../../GT5/src/native/native_w018CAD00.c#L691)
- [`nc_np_ib(void)`](../../GT5/src/native/native_w018CAD00.c#L692)
- [`np_on(void)`](../../GT5/src/native/native_w018CAD00.c#L695)
- [`nc_np_begin(const spu_context* ctx)`](../../GT5/src/native/native_w018CAD00.c#L724)
- [`nc_np_end(const spu_context* ctx)`](../../GT5/src/native/native_w018CAD00.c#L725)
- [`nc_np_report_now(void)`](../../GT5/src/native/native_w018CAD00.c#L726)
- [`nc_np_reset(void)`](../../GT5/src/native/native_w018CAD00.c#L727)
- [`np_on(void)`](../../GT5/src/native/native_w018CAD00.c#L751)
- [`np_enter(const spu_context* ctx, int ev)`](../../GT5/src/native/native_w018CAD00.c#L764)
- [`np_leave(const spu_context* ctx)`](../../GT5/src/native/native_w018CAD00.c#L765)
- [`ncc_ok(const spu_context* ctx, int k)`](../../GT5/src/native/native_w018CAD00.c#L793)
- [`NC_NATIVE(00008E80)`](../../GT5/src/native/native_w018CAD00.c#L821)
- [`na_ll_settle(spu_context* ctx)`](../../GT5/src/native/native_w018CAD00.c#L900): spu\_channels.c's spu\_ll\_settle, as its GETLLAR and PUTLLC run it: a lazy reservation (the one this GETLLAR replaces) whose line was written since is lost now, with its event
- [`na_stat_get(int k)`](../../GT5/src/native/native_w018CAD00.c#L923)
- [`na_mode(void)`](../../GT5/src/native/native_w018CAD00.c#L955): 0 = run the lifted function (GT5\_ALLOC=3: lifted too, 0x4330 watched)
- [`na_report(void)`](../../GT5/src/native/native_w018CAD00.c#L964)
- [`na_done(unsigned long long t0, int slot)`](../../GT5/src/native/native_w018CAD00.c#L1002)
- [`na_rd(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_w018CAD00.c#L1016): local store as the SPU sees it
- [`na_wr(uint8_t* ls, uint32_t a, uint32_t v)`](../../GT5/src/native/native_w018CAD00.c#L1024): cwd + shufb + stq: the word slot of a in its quadword
- [`na_lq(const uint8_t* ls, uint32_t a)`](../../GT5/src/native/native_w018CAD00.c#L1029)
- [`na_sq(uint8_t* ls, uint32_t a, u128 v)`](../../GT5/src/native/native_w018CAD00.c#L1035)
- [`na_rot(u128 q, uint32_t s)`](../../GT5/src/native/native_w018CAD00.c#L1040): rotqby
- [`na_ai(u128 v, uint32_t k)`](../../GT5/src/native/native_w018CAD00.c#L1050)
- [`na_u(uint32_t w0)`](../../GT5/src/native/native_w018CAD00.c#L1051)
- [`na_shl1(uint32_t n)`](../../GT5/src/native/native_w018CAD00.c#L1052): shl of 1 by n (SPU: counts 32..63 give 0)
- [`na_wrch(spu_context* ctx, uint32_t ch, uint32_t v)`](../../GT5/src/native/native_w018CAD00.c#L1060): the channels, through the runtime as the lifted code does Every DMA and every tag poll of these functions sits between `bid` and `bie` in the SPU code (0x4124 / 0x414C, 0x416C / 0x419C, 0x44B4 / 0x44CC, 0x454C / 0x456C ...
- [`na_poll(spu_context* ctx, uint32_t mask)`](../../GT5/src/native/native_w018CAD00.c#L1061): bid; wrch TagMask, wrch TagUpdate 0, rdch TagStat == mask; bie
- [`na_dma(spu_context* ctx, uint32_t lsa, uint32_t ea, uint32_t size, uint32_t tag, uint32_t cmd)`](../../GT5/src/native/native_w018CAD00.c#L1071)
- [`na_committed(uint32_t ea, uint32_t n)`](../../GT5/src/native/native_w018CAD00.c#L1078)
- [`na_ok(const spu_context* ctx)`](../../GT5/src/native/native_w018CAD00.c#L1085): the guards every entry shares: 1 = the native code may run
- [`na_flush(spu_context* ctx, uint32_t c, uint32_t ea, uint32_t keep)`](../../GT5/src/native/native_w018CAD00.c#L1094): 0x40A0
- [`na_shared(spu_context* ctx, uint32_t c, uint32_t size, u128 s1, int* lift)`](../../GT5/src/native/native_w018CAD00.c#L1123): s1 = r1 at its entry. Writes its frame, returns r3 (whole quadword). \*lift = 1: nothing done, run the lifted one.

## native_wgen.h

[GT5/src/native/native\_wgen.h](../../GT5/src/native/native_wgen.h), 265 lines

The run-time half of a generated native WWS job (scripts: src/native/wgen\_gen.py, which writes wgen\_\<image\>\_gen.inc at build time from this copy's own game files). Included by src/native/wgen\_\<image\>.c, which defines WG\_IMG / WG\_IMG\_NAME / WG\_ENV and then WG\_HOOK(...) for the job's entry.

In the log: `[wgen]`, `[wgen-hb]`, `[wgen-rt]`

- [`wg_read_mode(void)`](../../GT5/src/native/native_wgen.h#L58)
- [`wg_now(void)`](../../GT5/src/native/native_wgen.h#L77)
- [`wg_print(FILE* f)`](../../GT5/src/native/native_wgen.h#L79)
- [`wg_tick(void)`](../../GT5/src/native/native_wgen.h#L94)
- [`wg_forced(uint32_t pc)`](../../GT5/src/native/native_wgen.h#L179)
- [`wg_lifted_call(spu_context* ctx, uint32_t ret)`](../../GT5/src/native/native_wgen.h#L202)
- [`wgen_harness_mode(int m)`](../../GT5/src/native/native_wgen.h#L261)
- [`wgen_harness_report(FILE* f)`](../../GT5/src/native/native_wgen.h#L262)

## ppu_native.cpp

[GT5/src/native/ppu\_native.cpp](../../GT5/src/native/ppu_native.cpp), 266 lines

Native PPU functions: switch, counters and compare mode (see ppu\_native.h).

In the log: `[ppu-native]`

- [`now_ms()`](../../GT5/src/native/ppu_native.cpp#L22)
- [`gt5_ppu_native_register(const char* addr, int no_compare_form)`](../../GT5/src/native/ppu_native.cpp#L28)
- [`gt5_ppu_nat_tls_new(void)`](../../GT5/src/native/ppu_native.cpp#L41)
- [`gt5_ppu_nat_tick(void)`](../../GT5/src/native/ppu_native.cpp#L51)
- [`gt5_ppu_nat_lifted(int k)`](../../GT5/src/native/ppu_native.cpp#L89)
- [`sh_slot(const gt5_ppu_shadow* s, uint32_t a, int* found)`](../../GT5/src/native/ppu_native.cpp#L109)
- [`gt5_sh_read(gt5_ppu_shadow* s, uint32_t ea, void* dst, uint32_t n, int raw)`](../../GT5/src/native/ppu_native.cpp#L119)
- [`gt5_sh_write(gt5_ppu_shadow* s, uint32_t ea, const void* src, uint32_t n, int raw)`](../../GT5/src/native/ppu_native.cpp#L132)
- [`gt5_sh_p16(gt5_ppu_shadow* s, uint32_t ea)`](../../GT5/src/native/ppu_native.cpp#L149)
- [`reg_name(size_t off, char* out, size_t cap, const ppu_context* a, const ppu_context* b)`](../../GT5/src/native/ppu_native.cpp#L155)
- [`nan_q32(uint32_t x, uint32_t y)`](../../GT5/src/native/ppu_native.cpp#L179): A signaling NaN that only one side quieted (its quiet bit the one difference)
- [`nan_q64(uint64_t x, uint64_t y)`](../../GT5/src/native/ppu_native.cpp#L183)
- [`ctx_nan_quiet_only(size_t off, const ppu_context* a, const ppu_context* b)`](../../GT5/src/native/ppu_native.cpp#L188)
- [`mem_nan_quiet_only(gt5_ppu_shadow* s, uint32_t ad)`](../../GT5/src/native/ppu_native.cpp#L201)
- [`gt5_ppu_native_compare(ppu_context* ctx, gt5_ppu_shadow_fn shadow, void (*lifted)(ppu_context*), int k)`](../../GT5/src/native/ppu_native.cpp#L217)

## ppu_native.h

[GT5/src/native/ppu\_native.h](../../GT5/src/native/ppu_native.h), 102 lines

Native PPU functions: the run-time half (scripts/ppu\_native\_patch.py, src/native/ppu\_natives.txt).

Included at the end of each lifted PPU source the build copies with native functions in it (after the lifted code, so with its ppu\_recomp.h), and by ppu\_native.cpp. GT5\_PPU\_NATIVE=1 (default) the native functions GT5\_PPU\_NATIVE=0 the lifted ones, as before GT5\_PPU\_NATIVE=2 compare: on every call the native's compare form runs on a copy of the registers with its guest stores held in a log, then the lifted function runs for real; registers and stored bytes are compared and the first differences are logged ("\[ppu-native\] differ ...") Every 10 s while calls are made: "\[ppu-native\] ..." with the counts.

In the log: `[ppu-native]`

- [`gt5_ppu_nat_count(int k)`](../../GT5/src/native/ppu_native.h#L38)
- [`gt5_sh_zero(gt5_ppu_shadow* s, uint32_t ea, uint32_t n)`](../../GT5/src/native/ppu_native.h#L59): dcbz (n = 128)
- [`gt5_sh_r8(gt5_ppu_shadow* s, uint64_t a)`](../../GT5/src/native/ppu_native.h#L65)
- [`gt5_sh_r16(gt5_ppu_shadow* s, uint64_t a)`](../../GT5/src/native/ppu_native.h#L66)
- [`gt5_sh_r32(gt5_ppu_shadow* s, uint64_t a)`](../../GT5/src/native/ppu_native.h#L67)
- [`gt5_sh_r64(gt5_ppu_shadow* s, uint64_t a)`](../../GT5/src/native/ppu_native.h#L68)
- [`gt5_sh_w8(gt5_ppu_shadow* s, uint64_t a, uint8_t v)`](../../GT5/src/native/ppu_native.h#L69)
- [`gt5_sh_w16(gt5_ppu_shadow* s, uint64_t a, uint16_t v)`](../../GT5/src/native/ppu_native.h#L70)
- [`gt5_sh_w32(gt5_ppu_shadow* s, uint64_t a, uint32_t v)`](../../GT5/src/native/ppu_native.h#L71)
- [`gt5_sh_w64(gt5_ppu_shadow* s, uint64_t a, uint64_t v)`](../../GT5/src/native/ppu_native.h#L72)
- [`gt5_sh_ld16(gt5_ppu_shadow* s, void* dst, uint64_t ea)`](../../GT5/src/native/ppu_native.h#L73)
- [`gt5_sh_st16(gt5_ppu_shadow* s, uint64_t ea, const void* src)`](../../GT5/src/native/ppu_native.h#L74)
- [`gt5_nat_h(const void* r)`](../../GT5/src/native/ppu_native.h#L78)
- [`gt5_nat_r(void* r, __m128 h)`](../../GT5/src/native/ppu_native.h#L79)
- [`gt5_nat_fl(__m128 v, int nj)`](../../GT5/src/native/ppu_native.h#L80)
- [`gt5_nat_bsw(__m128 v)`](../../GT5/src/native/ppu_native.h#L81)
- [`gt5_nat_unbsw(__m128i v)`](../../GT5/src/native/ppu_native.h#L85)
- [`gt5_nat_vperm(__m128 a, __m128 b, __m128 c)`](../../GT5/src/native/ppu_native.h#L89): vmx\_vperm
- [`gt5_nat_vsldoi(__m128 a, __m128 b, unsigned sh)`](../../GT5/src/native/ppu_native.h#L93): vmx\_vsldoi
- [`gt5_sh_rawld(gt5_ppu_shadow* s, uint64_t ea)`](../../GT5/src/native/ppu_native.h#L100)
- [`gt5_sh_rawst(gt5_ppu_shadow* s, uint64_t ea, V val)`](../../GT5/src/native/ppu_native.h#L101)

## sgen_gen.py

[GT5/src/native/sgen\_gen.py](../../GT5/src/native/sgen_gen.py), 2414 lines

A whole WWS job image as ordinary C, made at build time from this copy's own game files.

sgen\_gen.py \<lifted spu\_recomp.c of the image\> \<output folder\> \[--image-from \<folder\>\] (natives.txt `generate`)

Writes \<output folder\>/sgen\_\<image\>\_gen.inc, which src/native/sgen\_\<image\>.c includes. Nothing of the game's code is in this script or in the repository: the instructions are read from this copy's files, as wgen\_gen.py does it, whose reading of the image (procedures, labels, jump tables) is used here.

In the log: `[sgen]`

- [`_kept(name, part, consts, variant, pair, blend, flush, arrays, vpinfo, room, state, cmd, table, ...)`](../../GT5/src/native/sgen_gen.py#L58): Where native\_skept.h takes hold (kept draws, rsx\_scene.h): the same code in every version, at other places. Found by the instructions that stand there (`look`), not by the image's name
- [`s32(x)`](../../GT5/src/native/sgen_gen.py#L107)
- [`s16(x)`](../../GT5/src/native/sgen_gen.py#L112)
- [`_cmp(f)`](../../GT5/src/native/sgen_gen.py#L118): ---- one word of the wordwise operations: (Python for constants, C text). x, y: the operands' words
- [`_s8(x)`](../../GT5/src/native/sgen_gen.py#L150)
- [`w_of(b, i)`](../../GT5/src/native/sgen_gen.py#L168)
- [`b_of(w)`](../../GT5/src/native/sgen_gen.py#L172)
- [`low_fill(m)`](../../GT5/src/native/sgen_gen.py#L176): bytes of a word (bit 0 = the high byte) an adder needs for the bytes m of its result: those and all below
- [`bits_of(m)`](../../GT5/src/native/sgen_gen.py#L184)
- [`bytes_of(d)`](../../GT5/src/native/sgen_gen.py#L188)
- [`Val.__init__(self, n, op, a, k, at, blk, p)`](../../GT5/src/native/sgen_gen.py#L195)
- [`R(v)`](../../GT5/src/native/sgen_gen.py#L203)
- [`Blk.__init__(self, key)`](../../GT5/src/native/sgen_gen.py#L212)
- [`Site.__init__(self, n, p, t, val, at)`](../../GT5/src/native/sgen_gen.py#L227)
- [`Proc.__init__(self, e, front)`](../../GT5/src/native/sgen_gen.py#L234)
- [`SGen.__init__(self, g)`](../../GT5/src/native/sgen_gen.py#L248)
- [`SGen.find_taken(self)`](../../GT5/src/native/sgen_gen.py#L264): ------------------------------------------------------------------------------------------- procedures reached
- [`SGen.outside(self, s)`](../../GT5/src/native/sgen_gen.py#L267): A call through a pointer that stands in a structure a global points to: the job manager's function table. Such a call takes the registers the call rules give arguments in; the others go to procedures of the image.
- [`SGen.reach(self, start, seen, ind)`](../../GT5/src/native/sgen_gen.py#L281)
- [`SGen.build_all(self)`](../../GT5/src/native/sgen_gen.py#L303): All procedures; again when that showed where a branch through a register goes that the reading of the image had not seen (a register set to an address some way before): more code belongs to the procedure then.
- [`SGen.build_once(self)`](../../GT5/src/native/sgen_gen.py#L316)
- [`SGen.sets(self, seen)`](../../GT5/src/native/sgen_gen.py#L331): The registers a procedure and everything it calls may read and write (`None`: a call through a pointer).
- [`SGen.new(self, op, a=(), k=None, at=0, blk=None)`](../../GT5/src/native/sgen_gen.py#L360): ------------------------------------------------------------------------------------------- SSA form
- [`SGen.const(self, w)`](../../GT5/src/native/sgen_gen.py#L364)
- [`SGen.build(self, e)`](../../GT5/src/native/sgen_gen.py#L371)
- [`SGen.blocks(self, P)`](../../GT5/src/native/sgen_gen.py#L390)
- [`SGen.ssa(self, P)`](../../GT5/src/native/sgen_gen.py#L418)
- [`SGen.livein(self, P, b, r)`](../../GT5/src/native/sgen_gen.py#L544)
- [`SGen.rd(self, P, b, r)`](../../GT5/src/native/sgen_gen.py#L557)
- [`SGen.fill(self, P, b, terms)`](../../GT5/src/native/sgen_gen.py#L564)
- [`SGen.ret(self, P, b)`](../../GT5/src/native/sgen_gen.py#L602)
- [`SGen.call(self, P, b, t, val, a, tail, item=True)`](../../GT5/src/native/sgen_gen.py#L614)
- [`SGen.args(self, txt)`](../../GT5/src/native/sgen_gen.py#L635)
- [`SGen.insn(self, P, b, a)`](../../GT5/src/native/sgen_gen.py#L648)
- [`SGen.addr(self, P, b, t)`](../../GT5/src/native/sgen_gen.py#L730): the operands of a load's or store's address: \[value or None, value or None, constant\]
- [`SGen.norm(self, fn, ar, at, blk)`](../../GT5/src/native/sgen_gen.py#L740): A helper call as one of the operations known here.
- [`SGen.ev(self, v)`](../../GT5/src/native/sgen_gen.py#L766): The value of an operation on constants, or None.
- [`SGen.shi(op, x, k)`](../../GT5/src/native/sgen_gen.py#L802)
- [`SGen.pmap(self, v)`](../../GT5/src/native/sgen_gen.py#L815): Where each byte of the result comes from: 16 times (operand, its byte) or (-1, the value); None: not such an operation, or one that depends on what isn't known here.
- [`SGen.lin(self, v)`](../../GT5/src/native/sgen_gen.py#L858): word 0 of v as (sum of values, constant)
- [`SGen.alin(self, a)`](../../GT5/src/native/sgen_gen.py#L877): a load's or store's address the same way
- [`SGen.values(self, P)`](../../GT5/src/native/sgen_gen.py#L884)
- [`SGen.simplify(self, P)`](../../GT5/src/native/sgen_gen.py#L892)
- [`SGen.simp1(self, v)`](../../GT5/src/native/sgen_gen.py#L937)
- [`SGen.is_sp(self, v)`](../../GT5/src/native/sgen_gen.py#L988)
- [`SGen.cxd_lin(self, x)`](../../GT5/src/native/sgen_gen.py#L991)
- [`SGen.refine(self, P)`](../../GT5/src/native/sgen_gen.py#L1001): Branches through registers that turned out to be returns or constants, and the stack slots that can be variables. True: the SSA form has to be made again with what was found.
- [`SGen.moreslots(self, P)`](../../GT5/src/native/sgen_gen.py#L1136)
- [`SGen.demand(self)`](../../GT5/src/native/sgen_gen.py#L1140): Which bytes of each value are needed. A procedure called through a pointer reads its arguments, but which of the procedures it is isn't known: a call hands over what any of them reads.
- [`SGen.allvals(self, P)`](../../GT5/src/native/sgen_gen.py#L1161)
- [`SGen.demand_once(self)`](../../GT5/src/native/sgen_gen.py#L1167)
- [`SGen.unsaved(self, P)`](../../GT5/src/native/sgen_gen.py#L1212)
- [`SGen.need(self, v, m)`](../../GT5/src/native/sgen_gen.py#L1225)
- [`SGen.root(self, P, b, it)`](../../GT5/src/native/sgen_gen.py#L1234)
- [`SGen.need_addr(self, bases)`](../../GT5/src/native/sgen_gen.py#L1261)
- [`SGen.store(self, P, b, it)`](../../GT5/src/native/sgen_gen.py#L1265)
- [`SGen.same_quad(self, p, q)`](../../GT5/src/native/sgen_gen.py#L1302)
- [`SGen.quiet(self, P, L, b, it)`](../../GT5/src/native/sgen_gen.py#L1307): no call and no transfer between the load L and the store
- [`SGen.retwant(self, Q, r, d)`](../../GT5/src/native/sgen_gen.py#L1327)
- [`SGen.push(self, v)`](../../GT5/src/native/sgen_gen.py#L1334)
- [`SGen.vonly(self, v)`](../../GT5/src/native/sgen_gen.py#L1385): An operation done on whole quadwords, whatever is needed of it.
- [`SGen.comp(self, v)`](../../GT5/src/native/sgen_gen.py#L1395): Where each byte of v comes from, through every shuffle, insertion and rotation with a known pattern: 16 times (value, byte) or (None, constant).
- [`SGen.words(self, v)`](../../GT5/src/native/sgen_gen.py#L1411): v as four words, each a word of some value ((value, word) or (None, constant)); None: not that simple.
- [`SGen.vmask(self, v)`](../../GT5/src/native/sgen_gen.py#L1425): which bytes of its quadword count
- [`SGen.vneed(self, v, m)`](../../GT5/src/native/sgen_gen.py#L1430): bytes m of v as an operand of a quadword operation: from one word if they lie in one
- [`SGen.vdem(self, v, d)`](../../GT5/src/native/sgen_gen.py#L1435)
- [`SGen.srcs(self, v, d)`](../../GT5/src/native/sgen_gen.py#L1461): which bytes of each operand the bytes d of the result depend on
- [`SGen.srcmask(pm, j)`](../../GT5/src/native/sgen_gen.py#L1508): the bytes of operand j that a shuffle takes
- [`SGen.oneword(m)`](../../GT5/src/native/sgen_gen.py#L1513): the only word the bytes m lie in, or None
- [`SGen.prefonly(op)`](../../GT5/src/native/sgen_gen.py#L1518): operands of which only the preferred word counts
- [`SGen.bitneed(op, a, j, i)`](../../GT5/src/native/sgen_gen.py#L1529): bytes of word i of operand j a bitwise operation can pass on (the others are fixed by a constant)
- [`SGen.shneed(op, d, k)`](../../GT5/src/native/sgen_gen.py#L1549)
- [`SGen.V(self, v)`](../../GT5/src/native/sgen_gen.py#L1566): the quadword of v
- [`SGen.W(self, v, i)`](../../GT5/src/native/sgen_gen.py#L1575): word i of v
- [`SGen.fromv(self, v)`](../../GT5/src/native/sgen_gen.py#L1586): its words are taken out of its quadword
- [`SGen.forms(self, v)`](../../GT5/src/native/sgen_gen.py#L1592): the C variables of v: "v" the quadword, 0..3 its words
- [`SGen.PV(self, v, m)`](../../GT5/src/native/sgen_gen.py#L1603): a quadword with the bytes m of v (vneed)
- [`SGen.pv(self, v)`](../../GT5/src/native/sgen_gen.py#L1618): a quadword of which only word 0 counts
- [`SGen.ls(self, q, k=0, align=0)`](../../GT5/src/native/sgen_gen.py#L1623): The place in local store of address q + k. align 16: of its quadword (+ k).
- [`SGen.field(self, q, d, n)`](../../GT5/src/native/sgen_gen.py#L1638): The place of n bytes, d bytes after address q but inside q's quadword (d counts round its end).
- [`SGen.load(self, v, o)`](../../GT5/src/native/sgen_gen.py#L1651): a load, all that is needed of it
- [`SGen.wexpr(self, v, i)`](../../GT5/src/native/sgen_gen.py#L1690): word i of an operation, from words
- [`SGen.bitexpr(self, op, a, i, m)`](../../GT5/src/native/sgen_gen.py#L1815)
- [`SGen.vexpr(self, v)`](../../GT5/src/native/sgen_gen.py#L1827): the whole operation on quadwords: the lift's own helper
- [`SGen.decl(self, P)`](../../GT5/src/native/sgen_gen.py#L1860)
- [`SGen.params(self, P)`](../../GT5/src/native/sgen_gen.py#L1888): \[(register, "v" or word)\] the procedure is handed
- [`SGen.pforms(d)`](../../GT5/src/native/sgen_gen.py#L1898)
- [`SGen.results(self, P)`](../../GT5/src/native/sgen_gen.py#L1903)
- [`SGen.sig(self, P)`](../../GT5/src/native/sgen_gen.py#L1910)
- [`SGen.hand(self, v, f)`](../../GT5/src/native/sgen_gen.py#L1919)
- [`SGen.slotc(self, r, f)`](../../GT5/src/native/sgen_gen.py#L1922)
- [`SGen.setc(r, f, x)`](../../GT5/src/native/sgen_gen.py#L1926)
- [`SGen.emit_call(self, s, o)`](../../GT5/src/native/sgen_gen.py#L1929)
- [`SGen.rvar(x, got)`](../../GT5/src/native/sgen_gen.py#L1968)
- [`SGen.emit_ret(self, P, n, o)`](../../GT5/src/native/sgen_gen.py#L1974)
- [`SGen.edge(self, P, b, t)`](../../GT5/src/native/sgen_gen.py#L1987): what a jump from b to t does: the values that come into t
- [`SGen.lab(k)`](../../GT5/src/native/sgen_gen.py#L2015)
- [`SGen.emit_proc(self, P)`](../../GT5/src/native/sgen_gen.py#L2018)
- [`SGen.cycles(self)`](../../GT5/src/native/sgen_gen.py#L2080): Which procedures can come round to themselves without a call through a pointer (SG\_DEEP looks at the stack pointer there), and how deep the stack can get between two such looks.
- [`SGen.frame(self, P)`](../../GT5/src/native/sgen_gen.py#L2114): how far below the stack pointer it was called with a procedure hands it on
- [`SGen.emit_dead(self, P, x)`](../../GT5/src/native/sgen_gen.py#L2125)
- [`SGen.emit_item(self, P, b, it, o)`](../../GT5/src/native/sgen_gen.py#L2129)
- [`SGen.emit_store(self, P, it, o)`](../../GT5/src/native/sgen_gen.py#L2166)
- [`SGen.bi_r0(self)`](../../GT5/src/native/sgen_gen.py#L2189): the address of a lifted function that is nothing but `bi $r0`: where a waiting interrupt is taken
- [`SGen.emit_kept(self)`](../../GT5/src/native/sgen_gen.py#L2197): What native\_skept.h needs of this program: the calls, with the registers as an array, and the places.
- [`SGen.emit(self)`](../../GT5/src/native/sgen_gen.py#L2211)
- [`front(img, blob, dis, lif, lifted, base=16384, entry=16432)`](../../GT5/src/native/sgen_gen.py#L2248): The image as wgen\_gen.py reads it, but for what is a procedure and where a jump table leads: there a guess too many only costs, here it would cut a procedure in two.
- [`generate(fr)`](../../GT5/src/native/sgen_gen.py#L2334): fr: front() of the image. The text of the .inc file, and the generator.
- [`shape(img, text)`](../../GT5/src/native/sgen_gen.py#L2344)
- [`text_for(img, blob, lifted, tools, base=16384, entry=16432)`](../../GT5/src/native/sgen_gen.py#L2348): The text of sgen\_\<img\>\_gen.inc: for 1.00's image, or one native\_ports.py recognised by its code (another version's).
- [`main()`](../../GT5/src/native/sgen_gen.py#L2359)

## sgen_w01695680.c

[GT5/src/native/sgen\_w01695680.c](../../GT5/src/native/sgen_w01695680.c), 15 lines

The WWS job w01695680 ("MdlSetJobArray": what is seen of every model of the track and scenery, and its drawing commands) as ordinary C, which sgen\_gen.py writes at build time from this copy's own game files. Switch GT5\_SGEN\_W01695680 (else GT5\_SGEN) = 0 lifted, 1 native; native\_sgen.h has the rest.

## skept_dear.h

[GT5/src/native/skept\_dear.h](../../GT5/src/native/skept_dear.h), 36 lines, tried by [test\_skept\_dear.cpp](../../GT5/linux/test_skept_dear.cpp)

Is a kept model worth keeping? The rule alone, for native\_skept.h; test: GT5/linux/test\_skept\_dear.cpp.

To record a part again costs the drawing thread about as much as drawing some four parts from what was kept saves it. So a recording counts SKD\_RECORD, and every part that goes out as it was kept pays 1, whether its model went whole, in pieces or part by part. Before, only a model that went whole paid: one restless part in a big model ran its account up until all its parts were drawn the game's own way for 10 seconds, then for 20, up to 160, although the others saved far more than that one cost.

A model over the limit rests. If it stays under it afterwards for as long as it rested, that is forgotten, so what was restless once (cars at the start, a gate that opens) doesn't rest for minutes the next time.

- [`skd_limit(uint32_t parts)`](../../GT5/src/native/skept_dear.h#L19): What a model may run up: far more than being new costs, which is about four recordings a part.
- [`skd_costs(skd_book* b, uint32_t w, uint32_t limit)`](../../GT5/src/native/skept_dear.h#L21): It cost w. 1: too much, it rests from now on, for b-\>rest pictures. Several jobs may be at the same model.
- [`skd_pays(skd_book* b, uint32_t parts, uint32_t now)`](../../GT5/src/native/skept_dear.h#L29): parts of it went out as they were kept, in picture now.

## skept_seen.h

[GT5/src/native/skept\_seen.h](../../GT5/src/native/skept_seen.h), 31 lines, tried by [test\_skept\_seen.cpp](../../GT5/linux/test_skept_seen.cpp)

Was this key there in the picture before, or in this one already? The rule alone, for native\_skept.h; test: GT5/linux/test\_skept\_seen.cpp.

A part is recorded only when its key comes the second time, so what is there for one picture costs nothing. Every kept part asks in every picture. Before, each key had one place. Two parts of one picture that shared it threw each other out in turn: both were new for ever, drawn the game's own way, and a model of the track that holds such a part never went whole. With the 1,100 to 1,500 keys of a full race that were some 36 parts in every picture (race so103, 30 Dec 2026). Now a key has four places, and the one that wasn't asked for the longest gives way.

- [`sks_again(uint32_t* seen, uint64_t h, uint32_t picture)`](../../GT5/src/native/skept_seen.h#L15): Several jobs may be at the same four: then one of two new ones is lost, and comes the next time.

## spu_native.c

[GT5/src/native/spu\_native.c](../../GT5/src/native/spu_native.c), 75 lines

The switch and the compare mode for native SPU functions (spu\_native.h).

In the log: `[spu-native]`

- [`_aligned_malloc(size_t size, size_t align)`](../../GT5/src/native/spu_native.c#L10)
- [`_InterlockedIncrement(volatile long* p)`](../../GT5/src/native/spu_native.c#L11)
- [`native_mode(void)`](../../GT5/src/native/spu_native.c#L14)
- [`gt5_spu_native_compare(spu_context* ctx, void (*native)(spu_context*), void (SPU_SV *lifted)(spu_context*), ...)`](../../GT5/src/native/spu_native.c#L30)

## spu_native.h

[GT5/src/native/spu\_native.h](../../GT5/src/native/spu_native.h), 25 lines

Native replacements of lifted SPU functions (see scripts/spu\_native\_patch.py and natives.txt).

A lifted SPU function does what the PS3's SPU did, step for step. A native one does the same job the way a PC would, and must leave the context and the local store exactly as the lifted one does. GT5\_SPU\_NATIVE picks which runs: 1 native (default) 0 lifted, as before 2 both: the lifted one on a copy, the native one for real, and every register and local-store byte compared; a difference is logged ("\[spu-native\] MISMATCH ...") and the lifted result is kept, so the game goes on correctly. Slow (a 256 KB copy per call): for testing.

In the log: `[spu-native]`

## spu_prof.py

[GT5/src/native/spu\_prof.py](../../GT5/src/native/spu_prof.py), 142 lines

How often each branch of the busiest SPU jobs' code runs, for the compiler.

spu\_prof.py \<spu\_prof.txt\> \<folder\> \<image\>... writes \<folder\>/\<image\>.\<contents\>.profdata for the images the table has and prints the names (cmake/spu\_prof.cmake) spu\_prof.py --pack \<spu\_prof.txt\> \<file\>... makes the table from `llvm-profdata merge -text` files, one an image, named \<image\>.txt

- [`profdata(recs)`](../../GT5/src/native/spu_prof.py#L33): \[(name, hash, counters)\] as an indexed profile (llvm/ProfileData/InstrProf\*.h: magic, version, hash type, where the hash table is; a summary; the table: buckets of records, then where each bucket is)
- [`table(path)`](../../GT5/src/native/spu_prof.py#L68): {image: \[(name, hash, counters)\]}
- [`pack(out, files)`](../../GT5/src/native/spu_prof.py#L89)
- [`main(a)`](../../GT5/src/native/spu_prof.py#L116)

## wgen_gen.py

[GT5/src/native/wgen\_gen.py](../../GT5/src/native/wgen_gen.py), 941 lines

An SPU job image (a WWS job, a SPURS job, the WWS job manager) as native code, made at build time from this copy's own game files.

wgen\_gen.py \<lifted spu\_recomp.c of the image\> \<output folder\> \[--image-from \<folder\>\] (natives.txt `generate`)

Writes \<output folder\>/wgen\_\<image\>\_gen.inc, which src/native/wgen\_\<image\>.c includes. Nothing of the game's code is in this script or in the repository: the instructions are read from this copy's EBOOT.elf (GT5/input) or job image files (GT5/analysis/spu\_miss), their meaning from this copy's SPU lifter (ps3recomp/tools/spu\_lifter.py, the same `_translate` the lift uses, so the arithmetic is the lift's by construction), and the lifted file supplies the lift's entry points.

In the log: `[wgen]`

- [`sha1_text(p)`](../../GT5/src/native/wgen_gen.py#L108)
- [`image_from_eboot(eboot, ea)`](../../GT5/src/native/wgen_gen.py#L112): The code a WWS job image loads at LS 0x4000, from the EBOOT (its 0xC0DEC0DE header).
- [`Insn.__init__(self, addr, raw, d)`](../../GT5/src/native/wgen_gen.py#L131)
- [`stub(out, img, why)`](../../GT5/src/native/wgen_gen.py#L137)
- [`main()`](../../GT5/src/native/wgen_gen.py#L143)
- [`generate(img, blob, lifted, tools, kind, base, entry, hooked)`](../../GT5/src/native/wgen_gen.py#L200): The text of wgen\_\<img\>\_gen.inc for an image native\_ports.py recognised by its code: another version's, not in the lists above. kind, base, entry as in them; hooked: the addresses of its hand-written natives.
- [`Gen.__init__(self, img, blob, dis, lif, lifted, desc=None, hooked=None)`](../../GT5/src/native/wgen_gen.py#L210)
- [`Gen.code(self, a)`](../../GT5/src/native/wgen_gen.py#L262): ---------------------------------------------------------------- analysis
- [`Gen.target(self, insn)`](../../GT5/src/native/wgen_gen.py#L265)
- [`Gen.reg(self, tok)`](../../GT5/src/native/wgen_gen.py#L269)
- [`Gen.find_entries(self)`](../../GT5/src/native/wgen_gen.py#L272): Strong entries: the job's entry and the targets of its calls. Weak ones: addresses the code builds with ila/il, or the image holds as a word, that are lift entries and start like a procedure (a stack store or stack ...
- [`Gen.table_targets(self, e, a)`](../../GT5/src/native/wgen_gen.py#L359): The labels a jump through a register at a can go to: the targets of an offset table right after the branch
- [`Gen.after_flow_break(self, x)`](../../GT5/src/native/wgen_gen.py#L382): nothing falls into x (the instruction before it, past nop padding, never goes on to the next)
- [`Gen.extent_end(self, e)`](../../GT5/src/native/wgen_gen.py#L389)
- [`Gen.block_const(self, i, reg, limit=12)`](../../GT5/src/native/wgen_gen.py#L393): The value of `reg` at instruction i when the straight-line code before it sets it to a constant (brsl rX,.+4 / il / ila, then ai / ori).
- [`Gen.writes(self, j)`](../../GT5/src/native/wgen_gen.py#L426)
- [`Gen.is_link_return(self, i)`](../../GT5/src/native/wgen_gen.py#L433)
- [`Gen.walk(self, e)`](../../GT5/src/native/wgen_gen.py#L436): The procedure at e: its body (instructions reached from e without leaving through a call, a return or a branch to another procedure), its labels, its jump tables.
- [`Gen.data_line(self, i)`](../../GT5/src/native/wgen_gen.py#L487): (C text, registers read, registers written, kind) of a non-control instruction.
- [`Gen.fp_barrier(self, c)`](../../GT5/src/native/wgen_gen.py#L525): A float operation's register operands through spu\_opq() (spu\_helpers.h): a procedure here is one C function where the lift had many, so a literal one lift function made (il, ilhu, ...) can reach a float operation of ...
- [`Gen.regs_of(self, i)`](../../GT5/src/native/wgen_gen.py#L547): (read, written) registers of instruction i (control ones included).
- [`Gen.call_target(self, i)`](../../GT5/src/native/wgen_gen.py#L567): ---------------------------------------------------------------- contracts
- [`Gen.contracts(self)`](../../GT5/src/native/wgen_gen.py#L573)
- [`Gen.exits_of(self, p, i)`](../../GT5/src/native/wgen_gen.py#L630): Static targets i can transfer to outside the procedure's body (tail calls).
- [`Gen.falls(self, i)`](../../GT5/src/native/wgen_gen.py#L645)
- [`Gen.dirty_points(self, p)`](../../GT5/src/native/wgen_gen.py#L652): Addresses in the body where an interrupt test goes (a lift entry the code reaches with something done since the last test that can make one pending), and calls / tails reached that way.
- [`Gen.makes_dirty(self, i)`](../../GT5/src/native/wgen_gen.py#L688)
- [`Gen.name(self, e)`](../../GT5/src/native/wgen_gen.py#L703): ---------------------------------------------------------------- emission
- [`Gen.emit(self)`](../../GT5/src/native/wgen_gen.py#L706)
- [`Gen.st(self, regs)`](../../GT5/src/native/wgen_gen.py#L742)
- [`Gen.ld(self, regs)`](../../GT5/src/native/wgen_gen.py#L745)
- [`Gen.emit_proc(self, p)`](../../GT5/src/native/wgen_gen.py#L748)
- [`Gen.dirty_after(self, i, a)`](../../GT5/src/native/wgen_gen.py#L780)
- [`Gen.handback(self, pc_expr, why)`](../../GT5/src/native/wgen_gen.py#L783): Hand the SPU to the lifted code at pc\_expr. A procedure its callers call with every register stored runs the lifted code from there in a bracket until it returns to this procedure's return address, and goes back to ...
- [`Gen.check(self, a)`](../../GT5/src/native/wgen_gen.py#L795)
- [`Gen.jump(self, p, t, dirty)`](../../GT5/src/native/wgen_gen.py#L800): A branch to t from procedure p (dirty: an interrupt may be pending, to be tested where the lift does).
- [`Gen.call(self, p, q, a, ret)`](../../GT5/src/native/wgen_gen.py#L816): A call of procedure q at a (link already set) that returns to ret.
- [`Gen.rt_call(self, a, ret, tg)`](../../GT5/src/native/wgen_gen.py#L836): A call into the runtime, as the lift makes it: every register in the context.
- [`Gen.local_switch(self, p, var)`](../../GT5/src/native/wgen_gen.py#L850): goto the label var names when it is one of this procedure's (a branch through a register)
- [`Gen.ied(self, i)`](../../GT5/src/native/wgen_gen.py#L857)
- [`Gen.cond(self, mn, reg)`](../../GT5/src/native/wgen_gen.py#L860)
- [`Gen.emit_insn(self, p, i)`](../../GT5/src/native/wgen_gen.py#L866)

## wgen_j75BFE68A.c

[GT5/src/native/wgen\_j75BFE68A.c](../../GT5/src/native/wgen_j75BFE68A.c), 19 lines

The WWS job manager j75BFE68A (the policy module every WWS job runs under) as native code: the code is generated at build time by wgen\_gen.py from this copy's own job image (wgen\_j75BFE68A\_gen.inc in the build folder); native\_wgen.h has the switch (GT5\_WGEN\_J75BFE68A / GT5\_WGEN = 0 lifted, 1 native, 2 compared) and the counters ("\[wgen\] j75BFE68A ..."). natives.txt: `j75BFE68A 00000A00 - wgen_j75BFE68A.c hooked`.

In the log: `[wgen]`

## wgen_jD58063CD.c

[GT5/src/native/wgen\_jD58063CD.c](../../GT5/src/native/wgen_jD58063CD.c), 19 lines

The sound job jD58063CD (socisynth: the mixer, its filters and resampler) as native code: the code is generated at build time by wgen\_gen.py from this copy's own job image (wgen\_jD58063CD\_gen.inc in the build folder); native\_wgen.h has the switch (GT5\_WGEN\_JD58063CD / GT5\_WGEN = 0 lifted, 1 native, 2 compared) and the counters ("\[wgen\] jD58063CD ..."). natives.txt: `jD58063CD 00000000 - wgen_jD58063CD.c hooked`.

In the log: `[wgen]`

## wgen_jEB79FDFC.c

[GT5/src/native/wgen\_jEB79FDFC.c](../../GT5/src/native/wgen_jEB79FDFC.c), 19 lines

The sound job jEB79FDFC (socepdideq: the EQ) as native code: the code is generated at build time by wgen\_gen.py from this copy's own job image (wgen\_jEB79FDFC\_gen.inc in the build folder); native\_wgen.h has the switch (GT5\_WGEN\_JEB79FDFC / GT5\_WGEN = 0 lifted, 1 native, 2 compared) and the counters ("\[wgen\] jEB79FDFC ..."). natives.txt: `jEB79FDFC 00000000 - wgen_jEB79FDFC.c hooked`.

In the log: `[wgen]`

## wgen_jFE031AF6.c

[GT5/src/native/wgen\_jFE031AF6.c](../../GT5/src/native/wgen_jFE031AF6.c), 19 lines

The sound job jFE031AF6 (socetverb: the reverb) as native code: the code is generated at build time by wgen\_gen.py from this copy's own job image (wgen\_jFE031AF6\_gen.inc in the build folder); native\_wgen.h has the switch (GT5\_WGEN\_JFE031AF6 / GT5\_WGEN = 0 lifted, 1 native, 2 compared) and the counters ("\[wgen\] jFE031AF6 ..."). natives.txt: `jFE031AF6 00000000 - wgen_jFE031AF6.c hooked`.

In the log: `[wgen]`

## wgen_w01606C00.c

[GT5/src/native/wgen\_w01606C00.c](../../GT5/src/native/wgen_w01606C00.c), 19 lines

The WWS job w01606C00 (a geometry job; its hand-written natives stay where they hook) as native code: the code is generated at build time by wgen\_gen.py from this copy's own game files (wgen\_w01606C00\_gen.inc in the build folder); native\_wgen.h has the switch (GT5\_WGEN\_W01606C00 / GT5\_WGEN = 0 lifted, 1 native, 2 compared) and the counters ("\[wgen\] w01606C00 ..."). natives.txt: `w01606C00 00004030 - wgen_w01606C00.c hooked`.

In the log: `[wgen]`

## wgen_w0163C080.c

[GT5/src/native/wgen\_w0163C080.c](../../GT5/src/native/wgen_w0163C080.c), 19 lines

The WWS job w0163C080 (a geometry job; its hand-written natives stay where they hook) as native code: the code is generated at build time by wgen\_gen.py from this copy's own game files (wgen\_w0163C080\_gen.inc in the build folder); native\_wgen.h has the switch (GT5\_WGEN\_W0163C080 / GT5\_WGEN = 0 lifted, 1 native, 2 compared) and the counters ("\[wgen\] w0163C080 ..."). natives.txt: `w0163C080 00004030 - wgen_w0163C080.c hooked`.

In the log: `[wgen]`

## wgen_w01695680.c

[GT5/src/native/wgen\_w01695680.c](../../GT5/src/native/wgen_w01695680.c), 19 lines

The WWS job w01695680 ("MdlSetJobArray", the model drawing job) as native code: the code is generated at build time by wgen\_gen.py from this copy's own game files (wgen\_w01695680\_gen.inc in the build folder); native\_wgen.h has the switch (GT5\_WGEN\_W01695680 / GT5\_WGEN = 0 lifted, 1 native, 2 compared) and the counters ("\[wgen\] w01695680 ..."). natives.txt: `w01695680 00004030 - wgen_w01695680.c hooked`.

In the log: `[wgen]`

## wgen_w018CAD00.c

[GT5/src/native/wgen\_w018CAD00.c](../../GT5/src/native/wgen_w018CAD00.c), 19 lines

The WWS job w018CAD00 (the per-batch geometry and cull job) as native code: the code is generated at build time by wgen\_gen.py from this copy's own game files (wgen\_w018CAD00\_gen.inc in the build folder); native\_wgen.h has the switch (GT5\_WGEN\_W018CAD00 / GT5\_WGEN = 0 lifted, 1 native, 2 compared) and the counters ("\[wgen\] w018CAD00 ..."). natives.txt: `w018CAD00 000107D8 - wgen_w018CAD00.c hooked`.

In the log: `[wgen]`
