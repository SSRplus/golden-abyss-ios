/* GE2RB postprocessing: run an actual unscaled VPCK instruction sequence against known packed words.
 * With a path argument, also write the translated fragment program for spirv-val or a GPU test. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "usse_internal.h"
#include "usse_spirv.h"

static uint8_t memory[0x2000];
uint8_t *recomp_mem = memory;
uint32_t recomp_watch_lo, recomp_watch_hi;
void recomp_watch_write(uint32_t a, uint32_t v, int width) { (void)a; (void)v; (void)width; }

static void put32(uint32_t a, uint32_t v) { memcpy(memory + a, &v, 4); }
static void put64(uint32_t a, uint64_t v) { memcpy(memory + a, &v, 8); }

/* VPCK <fmt>, F32: SA vec4 -> TEMP. Scale is zero. */
static uint64_t vpck(int fmt, int dst, int src, int mask) {
	return 8ull << 59 | 6ull << 41 | (uint64_t)fmt << 38 | (uint64_t)mask << 34 |
	       3ull << 30 | 3ull << 28 | (uint64_t)dst << 21 |
	       3ull << 19 | 1ull << 16 | 2ull << 14 | (uint64_t)(src / 2) << 8 |
	       (uint64_t)(src / 2 + 1) << 1;
}

/* VBW OR: keep the packed results in the mantissa of finite F32s, for pixel comparisons. */
static uint64_t result_word(int lane) {
	return 1ull << 62 | 2ull << 59 | 1ull << 35 | 2ull << 32 | 3ull << 28 |
	       (uint64_t)(8 + lane) << 21 | (uint64_t)lane << 7 | 40u;
}

int main(int argc, char **argv) {
	const uint32_t gxp = 0x1000, code = 192;   /* after the container and sampler header fields */
	const uint64_t words[] = {
		vpck(0, 0, 24, 7), vpck(1, 1, 28, 7), vpck(3, 2, 32, 1), vpck(4, 3, 34, 1),
		result_word(0), result_word(1), result_word(2), result_word(3),
	};
	const float samples[] = {300.75f, -1.75f, 25.875f, 0, INFINITY, -INFINITY, NAN, 0, 70000, 0, -40000};
	const uint32_t expected[] = {0x3f1900ff, 0x3f00807f, 0x3f00ffff, 0x3f008000};

	put32(gxp + 8, code + sizeof words);
	put32(gxp + 20, 1);   /* fragment */
	put32(gxp + 48, 16);
	put32(gxp + 60, sizeof words / sizeof words[0]);
	put32(gxp + 64, code - 64);
	for (unsigned i = 0; i < sizeof words / sizeof words[0]; i++) put64(gxp + code + i * 8, words[i]);
	UsseProgram *p = usse_decode_uncached(gxp);
	assert(p);
	UsseInst inst = {0};
	UsseDraw draw = {0};
	for (unsigned i = 0; i < sizeof samples / sizeof samples[0]; i++) draw.sa[24 + i].f = samples[i];
	draw.sa[40].u = 0x3f000000;
	usse_run_primary(p, &inst, &draw, 0, 0);
	for (unsigned i = 0; i < 4; i++) assert(inst.pa[8 + i].u == expected[i]);

	UsseFragLayout layout = {.color_pa_start=8, .color_type=TY_F32, .color_comps=4};
	uint32_t textures[256] = {0};
	int units[16] = {0}, nsmp = 0;
	usse_spirv_set_canonical_varyings(1);
	SpirvModule module = usse_spirv_translate(p, 0, &layout, textures, 16, units, &nsmp, 2, 0, 0, 0);
	if (!module.ok) { fprintf(stderr, "%s\n", module.err); return 1; }
	if (argc > 1) {
		FILE *f = fopen(argv[1], "wb");
		if (!f) { perror(argv[1]); return 1; }
		size_t n = fwrite(module.words, sizeof *module.words, module.nwords, f);
		if (fclose(f) || n != (size_t)module.nwords) return 1;
	}
	usse_spirv_free(&module);
	usse_program_free(p);
	puts("PASS: unscaled VPCK saturates, preserves truncation and maps NaN to zero");
	return 0;
}
